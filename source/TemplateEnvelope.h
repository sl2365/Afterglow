#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace afterglow::envelope
{
inline constexpr int historySize = 128;
inline constexpr int slotCount = 16;
inline float unit(float x) noexcept { return std::clamp(x, 0.0f, 1.0f); }
inline float timeCoefficient(float ms, double rate) noexcept
{
    return static_cast<float>(std::exp(-1.0 / (std::max(1.0, rate) * std::max(0.001, 0.001 * ms))));
}
struct Detector
{
    std::array<float, 2> hpState {}, lpState {};
    float envelope = 0;
    void reset() noexcept { *this = {}; }
    float step(float left, float right, float hp, float lp, bool highPass, bool lowPass,
               float gain, float attack, float release, float& detected) noexcept
    {
        float peak = 0;
        const std::array<float, 2> signals { left, right };
        for (std::size_t c = 0; c < signals.size(); ++c)
        {
            const float x = std::isfinite(signals[c]) ? std::clamp(signals[c], -64.0f, 64.0f) : 0.0f;
            hpState[c] = hp * hpState[c] + (1.0f - hp) * x;
            const float high = highPass ? x - hpState[c] : x;
            lpState[c] = lp * lpState[c] + (1.0f - lp) * high;
            peak = std::max(peak, std::abs(lowPass ? lpState[c] : high));
        }
        detected = unit(peak * gain);
        const float c = detected > envelope ? attack : release;
        envelope = unit(c * envelope + (1.0f - c) * detected);
        return envelope;
    }
};
// Continuous modulation moves from the current (possibly sequenced) setting
// toward the appropriate endpoint, with exact zero leaving that setting alone.
inline float modulate(float base, float envelope, float depth) noexcept
{
    const float amount = unit(envelope) * std::clamp(depth, -1.0f, 1.0f);
    return unit(base + amount * (amount >= 0 ? 1.0f - base : base));
}
// History samples packed together for lock-free consistent graph readings.
inline std::uint32_t pack(float input, float env) noexcept
{
    return (static_cast<std::uint32_t>(unit(input) * 65535.0f) << 16)
        | static_cast<std::uint32_t>(unit(env) * 65535.0f);
}
}
