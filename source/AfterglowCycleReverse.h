#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <optional>
#include <vector>

namespace afterglow::cycleReverse
{
using Stereo = std::array<float, 2>;

// Each voice reads backwards through already recorded audio. A cycle of H
// samples can have an extra H/2-sample tail; at its last sample the oldest
// read is almost 3H samples behind the write head. Allocate once in prepare.
class History
{
public:
    void prepare(int maximumCycle)
    {
        samples.resize(static_cast<size_t>(std::max(1, maximumCycle)) * 3u + 4u);
        reset();
    }
    void release() { std::vector<Stereo>().swap(samples); reset(); }
    void reset() noexcept { written = 0; }
    std::uint64_t count() const noexcept { return written; }
    void push(Stereo value) noexcept
    {
        if (samples.empty()) return;
        samples[static_cast<size_t>(written % samples.size())] = value;
        ++written;
    }
    float read(std::uint64_t index, size_t channel) const noexcept
    {
        if (samples.empty() || index >= written || written - index > samples.size())
            return 0.0f;
        return samples[static_cast<size_t>(index % samples.size())][channel];
    }
private:
    std::vector<Stereo> samples;
    std::uint64_t written = 0;
};

struct Shape
{
    float fadeIn = 0.05f, fadeOut = 0.05f, overlap = 0.10f;
    int safetyFade = 16;
};

// Cycles are launched exactly one cycle apart. Settings are latched at the
// boundary; changes do not move a running read head or truncate its capture.
// The old slice extends into earlier recorded audio to crossfade with the
// new slice, rather than shortening the cycle or changing its playback rate.
class Voice
{
public:
    void reset() noexcept { *this = {}; }

    Stereo render(const History& history, float requestedLength, const Shape& shape,
                  Stereo motion = {}) noexcept
    {
        // Round each hop with error diffusion: fractional host divisions do
        // not accumulate sample-rounding drift over repeated cycles.
        const double exactHop = std::max(1.0, static_cast<double>(requestedLength)) + hopRemainder;
        const int requestedHop = std::max(1, static_cast<int>(std::floor(exactHop + 0.5)));
        if (remaining == 0 && history.count() >= static_cast<std::uint64_t>(requestedHop))
        {
            hopRemainder = exactHop - requestedHop;
            retired = active;
            overlapLength = std::min({ retired.length - retired.position,
                                       requestedHop, retired.overlap });
            overlapLength = std::max(0, overlapLength);
            overlapPosition = 0;
            const int extension = static_cast<int>(std::min<std::uint64_t>(
                history.count() - static_cast<std::uint64_t>(requestedHop),
                static_cast<std::uint64_t>(std::lround(static_cast<double>(requestedHop)
                    * std::clamp(shape.overlap, 0.0f, 0.5f)))));
            active = {};
            active.start = history.count() - 1;
            active.length = requestedHop + extension;
            active.overlap = extension;
            const int safety = std::max(1, std::min(shape.safetyFade, requestedHop / 4));
            active.fadeIn = std::max(safety, static_cast<int>(std::lround(
                static_cast<double>(requestedHop) * std::clamp(shape.fadeIn, 0.0f, 1.0f))));
            active.fadeOut = std::max(safety, static_cast<int>(std::lround(
                static_cast<double>(requestedHop) * std::clamp(shape.fadeOut, 0.0f, 1.0f))));
            // If a shorter new cycle truncates the overlap, the crossfade
            // itself takes the retired voice to zero; keep its original envelope.
            remaining = requestedHop;
        }

        Stereo result {};
        if (remaining > 0)
        {
            const bool crossing = overlapPosition < overlapLength;
            const float blend = crossing
                ? static_cast<float>(overlapPosition + 1) / static_cast<float>(overlapLength)
                : 1.0f;
            for (size_t channel = 0; channel < result.size(); ++channel)
            {
                result[channel] = sample(active, history, channel, motion[channel]) * blend;
                if (crossing)
                    result[channel] += sample(retired, history, channel, motion[channel]) * (1.0f - blend);
            }
            if (crossing) { ++retired.position; ++overlapPosition; }
            ++active.position;
            --remaining;
        }
        else if (active.position < active.length)
        {
            // If a bigger requested cycle is not yet captured, finish the
            // old tail normally, then wait for the required new history.
            for (size_t channel = 0; channel < result.size(); ++channel)
                result[channel] = sample(active, history, channel, motion[channel]);
            ++active.position;
        }
        return result;
    }
private:
    struct Slice
    {
        std::uint64_t start = 0;
        int length = 0, position = 0, overlap = 0, fadeIn = 1, fadeOut = 1;
    };
    static float sample(const Slice& slice, const History& history, size_t channel,
                        float motion) noexcept
    {
        if (slice.position >= slice.length) return 0.0f;
        // Very short cycles must remain audible even with the safety ramp.
        const float gain = slice.length <= 2 ? 1.0f : std::min({
            1.0f,
            static_cast<float>(slice.position) / static_cast<float>(slice.fadeIn),
            static_cast<float>(slice.length - 1 - slice.position) / static_cast<float>(slice.fadeOut)
        });
        // Modulate only the read position, not the rhythm. Stay inside the
        // captured slice and make the motion vanish at its boundaries.
        const float edge = static_cast<float>(std::min(slice.position,
                                                        slice.length - 1 - slice.position));
        const float distance = static_cast<float>(slice.position)
                             + std::clamp(motion, -edge, edge);
        const auto index = static_cast<std::uint64_t>(distance);
        const auto next = std::min(index + 1, static_cast<std::uint64_t>(slice.length - 1));
        if (index > slice.start || next > slice.start) return 0.0f;
        const float a = history.read(slice.start - index, channel);
        const float b = history.read(slice.start - next, channel);
        return gain * (a + (b - a) * (distance - static_cast<float>(index)));
    }

    Slice active, retired;
    int remaining = 0, overlapLength = 0, overlapPosition = 0;
    double hopRemainder = 0.0;
};

// No assumptions about host time while stopped or when a host has no position.
class Transport
{
public:
    void reset() noexcept { *this = {}; }
    bool update(bool playing, std::optional<std::int64_t> sample,
                std::optional<double> ppq, int blockSize, double rate, double bpm) noexcept
    {
        bool changed = known && playing != wasPlaying;
        if (known && playing && wasPlaying)
        {
            if (sample && expectedSample)
                changed = changed || std::abs(static_cast<double>(*sample)
                    - static_cast<double>(*expectedSample)) > 1.0;
            else if (ppq && expectedPpq)
                changed = changed || std::abs(*ppq - *expectedPpq)
                    > std::max(0.05, std::abs(previousPpqDelta) * 0.3);
        }
        known = true;
        wasPlaying = playing;
        expectedSample = sample ? std::optional<std::int64_t>(*sample + blockSize) : std::nullopt;
        previousPpqDelta = static_cast<double>(blockSize) * bpm / (60.0 * std::max(1.0, rate));
        expectedPpq = ppq ? std::optional<double>(*ppq + previousPpqDelta) : std::nullopt;
        return changed;
    }
private:
    bool known = false, wasPlaying = false;
    std::optional<std::int64_t> expectedSample;
    std::optional<double> expectedPpq;
    double previousPpqDelta = 0.0;
};
}
