#pragma once

#include <JuceHeader.h>
#include "SequencerTargetOwnership.h"
#include <array>
#include <algorithm>
#include <cmath>

namespace afterglow::sequencer
{
constexpr int bankCount = 3;
constexpr int stepCount = 32;
// Gate parameters are deliberately shared; all other sequence IDs are bank-local.
inline juce::String bankId(const juce::String& id, int bank)
{
    return bank == 0 || id.startsWith("sequencerGate") ? id : id + "_b" + juce::String(bank + 1);
}
inline int bankForId(const juce::String& id)
{
    return id.endsWith("_b2") ? 1 : id.endsWith("_b3") ? 2 : 0;
}
inline juce::String baseId(const juce::String& id)
{
    return bankForId(id) == 0 ? id : id.dropLastCharacters(3);
}

constexpr int targetSlotCount = 16;
constexpr int rateChoiceCount = 14;

enum class Direction
{
    loop = 0,
    bounce,
    reverse,
    played,
    random,
    once
};

enum class GateStepMode
{
    off = 0,
    shortStep,
    longStep,
    rest
};

enum class Waveform
{
    saw = 0,
    sawDouble,
    sawDown,
    sawDownDouble,
    sine,
    sineDouble,
    triangle,
    triangleDouble,
    pulse25,
    pulse25Double,
    square,
    squareDouble,
    pulse75,
    pulse75Double
};

// Switches and enumerated selectors may use the mirrored magnitude response.
// Automatic detects JUCE bool/choice parameters; explicit overrides support
// float-backed radios and rotary choices without changing any parameter IDs.
enum class TargetResponse { automatic, continuous, mirrored };

struct TargetInfo
{
    const char* parameterId;
    const char* displayName;
    TargetResponse response = TargetResponse::automatic;
};

inline constexpr std::array<TargetInfo, 83> targets
{{
    { "timeL", "Left Time" },
    { "timeR", "Right Time" },
    { "tap1Time", "Tap 1 Time" },
    { "tap1Pan", "Tap 1 Pan" },
    { "tap1Level", "Tap 1 Vol" },
    { "tap2Time", "Tap 2 Time" },
    { "tap2Pan", "Tap 2 Pan" },
    { "tap2Level", "Tap 2 Vol" },
    { "tap3Time", "Tap 3 Time" },
    { "tap3Pan", "Tap 3 Pan" },
    { "tap3Level", "Tap 3 Vol" },
    { "tap4Time", "Tap 4 Time" },
    { "tap4Pan", "Tap 4 Pan" },
    { "tap4Level", "Tap 4 Vol" },
    { "feedback", "Feedback" },
    { "cross", "Cross" },
    { "spread", "Spread" },
    { "duck", "Duck" },
    { "duckAttack", "Duck Attack" },
    { "duckRelease", "Duck Release" },
    { "diffusionAmount", "Diff Amount" },
    { "diffusionSize", "Diff Size" },
    { "modulationAmount", "Mod Amount" },
    { "modulationRate", "Mod Rate" },
    { "pitchShift", "Pitch Shift" },
    { "pitchDetune", "Pitch Detune" },
    { "ghostShift", "Ghost Shift" },
    { "ghostDetune", "Ghost Detune" },
    { "phaserResonance", "Phaser Res" },
    { "phaserStages", "Phaser Stage" },
    { "pitchMix", "Pitch Mix" },
    { "mix", "Dry / Wet" },
    { "lowCut", "Lo Cut" },
    { "highCut", "Hi Cut" },
    { "output", "Output" },
    { "drive", "Dist" },
    { "age", "Age" },
    { "wow", "Wow" },
    { "flutter", "Flutter" },
    { "sequencerAttack", "Seq Attack" },
    { "sequencerRelease", "Seq Release" },
    { "sequencerPeak", "Seq Depth" },
    { "sequencerMove", "Seq Offset" },
    { "sequencerStart", "Seq Start" },
    { "sequencerEnd", "Seq End" },
    { "twinTapeSpeed1", "Tape I Speed" },
    { "twinTapeSpeed2", "Tape II Speed" },
    { "twinTapeAge1", "Tape I Age" },
    { "twinTapeShine1", "Tape I Shine" },
    { "twinTapeAge2", "Tape II Age" },
    { "twinTapeShine2", "Tape II Shine" },
    { "twinTapeGain1", "Tape I Gain" },
    { "twinTapeGain2", "Tape II Gain" },
    { "sequencerGateShortLength", "Gate Short" },
    { "sequencerGateLongLength", "Gate Long" },
    { "sequencerAttack_b2", "S2 Att" },
    { "sequencerRelease_b2", "S2 Rel" },
    { "sequencerPeak_b2", "S2 Depth" },
    { "sequencerMove_b2", "S2 Offset" },
    { "sequencerStart_b2", "S2 Start" },
    { "sequencerEnd_b2", "S2 End" },
    { "sequencerAttack_b3", "S3 Att" },
    { "sequencerRelease_b3", "S3 Rel" },
    { "sequencerPeak_b3", "S3 Depth" },
    { "sequencerMove_b3", "S3 Offset" },
    { "sequencerStart_b3", "S3 Start" },
    { "sequencerEnd_b3", "S3 End" },
    { "sequencerGateAttack", "Gate Att" },
    { "sequencerGateRelease", "Gate Rel" },
    { "cycleFadeIn", "Cycle Fade In" },
    { "cycleFadeOut", "Cycle Fade Out" },
    { "cycleOverlap", "Cycle Overlap" },
    { "cyclePan", "Cycle Pan" },
    { "freeze", "Freeze" },
    { "bypass", "Bypass" },
    { "envSensitivity", "ENV Sens" },
    { "envAttack", "ENV Attack" },
    { "envRelease", "ENV Release" },
    { "envHP", "ENV HP" },
    { "envLP", "ENV LP" },
    { "envDepth", "ENV Depth" },
    { "envEnabled", "ENV Power" },
    { "envExternal", "ENV Source" }
}};

inline constexpr int sequencerAttackTargetChoice = 40;
inline constexpr int sequencerReleaseTargetChoice = 41;
inline constexpr int sequencerDepthTargetChoice = 42;
inline constexpr int sequencerOffsetTargetChoice = 43;
inline constexpr int sequencerStartTargetChoice = 44;
inline constexpr int sequencerEndTargetChoice = 45;
inline constexpr int twinTapeSpeed1TargetChoice = 46;
inline constexpr int twinTapeSpeed2TargetChoice = 47;
inline constexpr int twinTapeAge1TargetChoice = 48;
inline constexpr int twinTapeShine1TargetChoice = 49;
inline constexpr int twinTapeAge2TargetChoice = 50;
inline constexpr int twinTapeShine2TargetChoice = 51;
inline constexpr int twinTapeGain1TargetChoice = 52;
inline constexpr int twinTapeGain2TargetChoice = 53;
inline constexpr int sequencerGateShortTargetChoice = 54;
inline constexpr int sequencerGateLongTargetChoice = 55;

inline constexpr int sequencerGateAttackTargetChoice = 68;
inline constexpr int sequencerGateReleaseTargetChoice = 69;
inline constexpr int cycleFadeInTargetChoice = 70;
inline constexpr int cycleFadeOutTargetChoice = 71;
inline constexpr int cycleOverlapTargetChoice = 72;
inline constexpr int cyclePanTargetChoice = 73;
inline constexpr int freezeSwitchTargetChoice = 74;
inline constexpr int bypassTargetChoice = 75;

inline constexpr int envSensitivityTargetChoice = 76;
inline constexpr int envAttackTargetChoice = 77;
inline constexpr int envReleaseTargetChoice = 78;
inline constexpr int envHPTargetChoice = 79;
inline constexpr int envLPTargetChoice = 80;
inline constexpr int envDepthTargetChoice = 81;
inline constexpr int envEnabledTargetChoice = 82;
inline constexpr int envExternalTargetChoice = 83;
inline constexpr int envBank = 3; // View identity, never a clock.
inline constexpr bool isEnvelopeDestination(int choice) noexcept
{
    // Only implemented effect parameters. No ENV, sequencer or Gate feedback.
    return (choice >= 1 && choice <= 39) || (choice >= 46 && choice <= 53)
        || (choice >= 70 && choice <= 75);
}
inline constexpr int canonicalTargetChoice(int choice) noexcept { return choice; }
inline juce::String envTargetId(int slot) { return "envTarget" + juce::String(slot + 1); }
inline juce::String envTargetDepthId(int slot) { return envTargetId(slot) + "_depth"; }
inline juce::String envTargetEnabledId(int slot) { return envTargetId(slot) + "_enabled"; }

inline constexpr int bankControlChoice(int baseChoice, int bank) noexcept
{
    return bank == 0 ? baseChoice : 56 + (bank - 1) * 6 + baseChoice - sequencerAttackTargetChoice;
}

inline int targetChoiceForParameter(const juce::String& parameterId)
{
    for (size_t index = 0; index < targets.size(); ++index)
        if (parameterId == targets[index].parameterId)
            return static_cast<int>(index) + 1;
    return 0;
}

inline juce::String targetName(int choice)
{
    if (choice <= 0 || choice > static_cast<int>(targets.size()))
        return {};
    return targets[static_cast<size_t>(choice - 1)].displayName;
}

inline juce::String stepParameterId(int step, int bank = 0)
{
    return bankId("seqStep" + juce::String(step + 1), bank);
}

inline juce::String gateStepParameterId(int step)
{
    return "sequencerGateStep" + juce::String(step + 1);
}

inline GateStepMode gateStepModeFromChoice(float choice) noexcept
{
    return static_cast<GateStepMode>(juce::jlimit(
        static_cast<int>(GateStepMode::off),
        static_cast<int>(GateStepMode::rest),
        static_cast<int>(std::lround(choice))));
}

// Two cascaded one-poles give an S-shaped step response, with a soft start
// and tail. Keep both states across interrupted pulses and routing changes.
inline double gateSmoothingCoefficient(float milliseconds, double sampleRate) noexcept
{
    // Zero is a true hard edge, not a short ramp. Avoid division by zero.
    if (milliseconds <= 0.0f) return 1.0;
    const double seconds = 0.001 * std::clamp(static_cast<double>(milliseconds), 0.0, 100.0);
    return -std::expm1(-1.0 / (seconds * (std::max)(1.0, sampleRate)));
}

class GateEnvelope
{
public:
    void reset() noexcept { stage = gain = 1.0; }
    bool open() const noexcept { return stage == 1.0 && gain == 1.0; }

    float advance(float target, double attack, double release) noexcept
    {
        const double end = static_cast<double>(target);
        if (stage == end && gain == end)
            return target;
        // Bypass both stages on an instantaneous opening/closing edge,
        // even when the previous pulse was interrupted mid-envelope.
        if ((attack >= 1.0 && (end > stage || end > gain))
            || (release >= 1.0 && (end < stage || end < gain)))
        {
            stage = gain = end;
            return target;
        }
        stage += (end - stage) * (end > stage ? attack : release);
        // Choose the second stage's time by its own direction: when the
        // target reverses, it can finish its current motion before turning.
        gain += (stage - gain) * (stage > gain ? attack : release);
        // Snap only below -140 dB of remaining gain error, avoiding tails
        // that never reach exact unity/silence and allowing idle paths to sleep.
        if (std::abs(end - stage) < 1.0e-7 && std::abs(end - gain) < 1.0e-7)
            stage = gain = end;
        return static_cast<float>(gain);
    }
private:
    double stage = 1.0, gain = 1.0;
};

// Preserve Afterglow's released choice values; Output is appended.
enum class GateRoutingMode { input = 0, effect = 1, feedback = 2, off = 3, output = 4 };
inline constexpr int gateModeCount = 5;
inline constexpr bool gateModeEnabled(int mode) noexcept
{
    return mode >= 0 && mode < gateModeCount && mode != static_cast<int>(GateRoutingMode::off);
}

// The first three physical gain points retain Template's ordering; append
// Feedback as an independent fourth envelope. OFF selects no envelope.
inline constexpr int gateEnvelopeRoute(int mode) noexcept
{
    switch (static_cast<GateRoutingMode>(mode))
    {
        case GateRoutingMode::input: return 0;
        case GateRoutingMode::effect: return 1;
        case GateRoutingMode::output: return 2;
        case GateRoutingMode::feedback: return 3;
        case GateRoutingMode::off: default: return -1;
    }
}

// Independent envelopes at the four insertion points. A mode change
// returns the outgoing route to unity using GT ATT (instantaneous at 0 ms).
class GateRouteEnvelopes
{
public:
    void reset() noexcept { for (auto& envelope : routes) envelope.reset(); }
    bool open() const noexcept { return routes[0].open() && routes[1].open() && routes[2].open() && routes[3].open(); }
    std::array<float, 4> advance(int mode, float target, double attack, double release) noexcept
    {
        std::array<float, 4> gains { 1.0f, 1.0f, 1.0f, 1.0f };
        const int selectedRoute = gateEnvelopeRoute(mode);
        for (size_t route = 0; route < routes.size(); ++route)
        {
            const bool selected = selectedRoute == static_cast<int>(route);
            if (selected || !routes[route].open())
                gains[route] = routes[route].advance(selected ? target : 1.0f, attack, release);
        }
        return gains;
    }
private:
    std::array<GateEnvelope, 4> routes {};
};

inline float gateStepTarget(GateStepMode mode, float position,
                            float shortLength, float longLength) noexcept
{
    position = juce::jlimit(0.0f, 1.0f, position);
    shortLength = juce::jlimit(0.10f, 0.60f, shortLength);
    longLength = juce::jlimit(0.65f, 0.95f, longLength);

    switch (mode)
    {
        case GateStepMode::shortStep:
            return position < shortLength ? 1.0f : 0.0f;
        case GateStepMode::longStep:
            return position < longLength ? 1.0f : 0.0f;
        case GateStepMode::rest:
            return 1.0f;
        case GateStepMode::off:
        default:
            return 0.0f;
    }
}

inline juce::String targetParameterId(int slot, int bank = 0)
{
    return bankId("seqTarget" + juce::String(slot + 1), bank);
}

using TargetLayout = dca::targetOwnership::Layout<bankCount, targetSlotCount, targets.size()>;

inline bool isTargetAssignmentId(const juce::String& id)
{
    const auto base = baseId(id);
    if (base.startsWith("envTarget"))
    {
        const auto envNumber = base.substring(9);
        return envNumber.isNotEmpty() && envNumber.containsOnly("0123456789");
    }
    if (!base.startsWith("seqTarget")) return false;
    const auto number = base.substring(9);
    return number.isNotEmpty() && number.containsOnly("0123456789");
}

inline juce::String targetEnabledParameterId(int slot, int bank = 0)
{
    return bankId("seqTargetEnabled" + juce::String(slot + 1), bank);
}

inline juce::String targetDepthParameterId(int slot, int bank = 0)
{
    return bankId(targetParameterId(slot) + "_depth", bank);
}

inline juce::String targetPhaseParameterId(int slot, int bank = 0)
{
    return bankId(targetParameterId(slot) + "_phase", bank);
}

inline double phaseWithTargetOffset(double phase, int length, Direction direction,
                                    float phaseFraction) noexcept
{
    // A full turn is identical to zero. ONCE never wraps or retriggers.
    phaseFraction = juce::jlimit(0.0f, 1.0f, phaseFraction);
    if (phaseFraction <= 0.0f || phaseFraction >= 1.0f)
        return phase;
    length = juce::jmax(1, length);
    const int cycleLength = direction == Direction::bounce && length > 1
                          ? 2 * (length - 1)
                          : direction == Direction::random ? length * 8 : length;
    return phase + static_cast<double>(phaseFraction) * cycleLength;
}

inline float applyTargetDepth(float canonicalSequenceValue, bool,
                              float depth) noexcept
{
    // Both sequence displays share one canonical domain: 0.5 is
    // neutral, Unipolar uses 0.5-1.0 and Bipolar uses 0.0-1.0. Moving towards
    // that neutral point makes 0% hold the saved destination and 100% retain
    // the established modulation exactly.
    canonicalSequenceValue = juce::jlimit(
        0.0f, 1.0f, canonicalSequenceValue);
    depth = juce::jlimit(0.0f, 1.0f, depth);
    return 0.5f + (canonicalSequenceValue - 0.5f) * depth;
}

// Only the owning bank/slot may publish modulation for a destination.
struct ModulationSample
{
    float canonical = 0.5f, depth = 0.0f;
    bool assigned = false, bipolar = false, negative = false;
};
using ModulationFrame = std::array<ModulationSample, targets.size() + 1>;
inline float modulatedNormalised(float base, const ModulationSample& sample) noexcept
{
    const float canonical = applyTargetDepth(sample.canonical, sample.bipolar, sample.depth);
    if (sample.bipolar)
        return base + (2.0f * canonical - 1.0f) * juce::jmin(base, 1.0f - base);
    const float amount = juce::jlimit(0.0f, 1.0f, 2.0f * canonical - 1.0f);
    return sample.negative ? base - amount * base : base + amount * (1.0f - base);
}
// Both unipolar polarities store magnitude in canonical [0.5, 1].
// Bipolar stores signed values in [0, 1]. Select a discrete state from
// the shaped step FIRST, then apply the individual target depth to that
// state, never to the raw step magnitude before its threshold.
inline float mirroredSelectorNormalised(float base, const ModulationSample& sample,
                                        int choiceCount) noexcept
{
    if (choiceCount < 2) return base;
    const float signedValue=2.0f*juce::jlimit(0.0f,1.0f,sample.canonical)-1.0f;
    const float magnitude=sample.bipolar?std::abs(signedValue):juce::jlimit(0.0f,1.0f,signedValue);
    const float depth=juce::jlimit(0.0f,1.0f,sample.depth);
    if (depth <= 0.0f) return base;
    // A binary switch has no partial state. Below half depth retain the
    // saved state; at half depth or greater use the visible +/-50% crossing.
    if (choiceCount == 2)
        return depth >= 0.5f ? (magnitude >= 0.5f ? 1.0f : 0.0f) : base;
    const float intervals=static_cast<float>(choiceCount-1);
    const float selected=std::round(magnitude*intervals)/intervals;
    // For a radio group, depth limits movement from its saved choice toward
    // the already selected option; snap the result to a legal choice.
    return std::round((base+(selected-base)*depth)*intervals)/intervals;
}
inline float combineModulation(float base, const std::array<ModulationFrame, bankCount>& frames,
                               int target, int selectorChoiceCount = 0) noexcept
{
    for (const auto& frame : frames)
    {
        const auto& sample = frame[static_cast<size_t>(target)];
        if (sample.assigned)
            return juce::jlimit(0.0f, 1.0f, selectorChoiceCount > 0
                ? mirroredSelectorNormalised(base, sample, selectorChoiceCount) : modulatedNormalised(base, sample));
    }
    return juce::jlimit(0.0f, 1.0f, base);
}
// The visible Power LED is the opposite of the stored Bypass parameter.
// Evaluate the shared switch threshold in Power space, then return Bypass
// space to the existing audio crossfade and animation code.
inline float combineBypassAsPower(float baseBypass,
    const std::array<ModulationFrame, bankCount>& frames) noexcept
{
    return 1.0f - combineModulation(1.0f - baseBypass, frames, bypassTargetChoice, 2);
}
inline double beatsForRate(int rateIndex) noexcept
{
    constexpr std::array<double, rateChoiceCount> beats
    {
        1.0 / 32.0, 1.0 / 24.0, 1.0 / 16.0, 1.0 / 12.0,
        1.0 / 8.0, 1.0 / 6.0, 1.0 / 4.0, 1.0 / 3.0,
        1.0 / 2.0, 2.0 / 3.0, 1.0, 4.0 / 3.0, 2.0, 4.0
    };
    return beats[static_cast<size_t>(juce::jlimit(
        0, rateChoiceCount - 1, rateIndex))];
}

inline unsigned hash(unsigned value) noexcept
{
    value ^= value >> 16;
    value *= 0x7feb352dU;
    value ^= value >> 15;
    value *= 0x846ca68bU;
    value ^= value >> 16;
    return value;
}

inline int greatestCommonDivisor(int left, int right) noexcept
{
    while (right != 0)
    {
        const int remainder = left % right;
        left = right;
        right = remainder;
    }
    return left;
}

inline int randomOffset(int tick, int length) noexcept
{
    if (length <= 1)
        return 0;
    const int shuffle = tick / length;
    const int position = tick % length;
    const unsigned seed = hash(static_cast<unsigned>(length * 131
                                                     + shuffle * 977));
    int stride = 1 + static_cast<int>(seed
        % static_cast<unsigned>(length - 1));
    while (greatestCommonDivisor(stride, length) != 1)
        stride = stride % (length - 1) + 1;
    const int offset = static_cast<int>(
        hash(static_cast<unsigned>(length) ^ 0x9e3779b9U)
        % static_cast<unsigned>(length));
    return (offset + (shuffle & 1) + position * stride) % length;
}

struct Position
{
    int current = 0;
    int previous = 0;
    float fraction = 0.0f;
};

// One-shot playback has a half-open range. Never wrap the gate or modulation.
inline bool oncePhaseActive(double phase, int length) noexcept
{
    return phase >= 0.0 && phase < static_cast<double>(length);
}

inline Position positionForPhase(double phase, int length,
                                 Direction direction) noexcept
{
    length = juce::jmax(1, length);
    if (direction == Direction::once)
    {
        phase = juce::jlimit(0.0, static_cast<double>(length), phase);
        const int tick = juce::jmin(length - 1, static_cast<int>(std::floor(phase)));
        return { tick, juce::jmax(0, tick - 1),
                 static_cast<float>(phase - static_cast<double>(tick)) };
    }
    const int cycleLength = direction == Direction::bounce && length > 1
                          ? 2 * (length - 1)
                          : direction == Direction::random ? length * 8
                          : length;
    phase = std::fmod(phase, static_cast<double>(cycleLength));
    if (phase < 0.0)
        phase += static_cast<double>(cycleLength);
    const int tick = juce::jlimit(
        0, cycleLength - 1, static_cast<int>(std::floor(phase)));
    const auto offsetAt = [=](int value)
    {
        value = (value % cycleLength + cycleLength) % cycleLength;
        if (direction == Direction::reverse)
            return length - 1 - value;
        if (direction == Direction::bounce && value >= length)
            return cycleLength - value;
        if (direction == Direction::random)
            return randomOffset(value, length);
        return value;
    };
    return { offsetAt(tick), offsetAt(tick - 1),
             static_cast<float>(phase - std::floor(phase)) };
}

inline float transition(float previous, float current, float position,
                        float attack, float release) noexcept
{
    previous = juce::jlimit(0.0f, 1.0f, previous);
    current = juce::jlimit(0.0f, 1.0f, current);
    if (std::abs(current - previous) <= 0.0001f)
        return current;
    const float amount = juce::jlimit(
        0.0f, 1.0f, current >= previous ? attack : release);
    if (amount <= 0.000001f)
        return current;
    const float progress = juce::jlimit(0.0f, 1.0f, position / amount);
    const float eased = 1.0f - (1.0f - progress) * (1.0f - progress);
    return previous + eased * (current - previous);
}

inline float applyDepthOffset(float value, float minimum, float maximum,
                              float depth, float offsetAmount,
                              bool bipolar) noexcept
{
    value = juce::jlimit(0.0f, 1.0f, value);
    minimum = juce::jlimit(0.0f, 1.0f, minimum);
    maximum = juce::jlimit(minimum, 1.0f, maximum);
    depth = juce::jlimit(-1.0f, 1.0f, depth);
    offsetAmount = juce::jlimit(-1.0f, 1.0f, offsetAmount);
    const float lowerLimit = bipolar ? -1.0f : 0.0f;
    const auto toWorking = [lowerLimit](float input)
    {
        return juce::jlimit(lowerLimit, 1.0f, 2.0f * input - 1.0f);
    };
    const auto fromWorking = [](float input)
    {
        return juce::jlimit(0.0f, 1.0f, 0.5f * (input + 1.0f));
    };
    float workingValue = toWorking(value);
    float workingMinimum = toWorking(minimum);
    float workingMaximum = toWorking(maximum);
    if (depth <= 0.0f)
    {
        // Preserve the original contraction and neutral arithmetic exactly.
        const float scale = 1.0f + depth;
        workingValue *= scale;
        workingMinimum *= scale;
        workingMaximum *= scale;
    }
    else
    {
        // Positive DEPTH is the inverse of contraction: every step travels
        // linearly toward its full-scale endpoint, including silent steps.
        // Both unipolar modes share a positive magnitude; the negative mode's
        // sign is applied later. Bipolar retains the original sign (zero ties
        // go toward positive full scale). The original steps are never edited.
        const auto expand = [depth, bipolar](float input)
        {
            const float endpoint = bipolar && input < 0.0f ? -1.0f : 1.0f;
            return input * (1.0f - depth) + endpoint * depth;
        };
        workingValue = expand(workingValue);
        workingMinimum = expand(workingMinimum);
        workingMaximum = expand(workingMaximum);
    }
    const float offset = offsetAmount >= 0.0f
        ? offsetAmount * (1.0f - workingMaximum)
        : (-offsetAmount) * (lowerLimit - workingMinimum);
    return fromWorking(workingValue + offset);
}

inline float evaluate(
    const std::array<float, stepCount>& steps,
    double phase, int firstStep, int lastStep, Direction direction,
    float attack, float release, int* activeStep = nullptr) noexcept
{
    firstStep = juce::jlimit(0, stepCount - 1, firstStep);
    lastStep = juce::jlimit(firstStep, stepCount - 1, lastStep);
    const auto position = positionForPhase(
        phase, lastStep - firstStep + 1, direction);
    const int currentStep = firstStep + position.current;
    const int previousStep = firstStep + position.previous;
    if (activeStep != nullptr)
        *activeStep = currentStep;
    return transition(steps[static_cast<size_t>(previousStep)],
                      steps[static_cast<size_t>(currentStep)],
                      position.fraction, attack, release);
}

inline std::array<float, stepCount> makeWaveform(Waveform waveform,
                                                 bool bipolar) noexcept
{
    std::array<float, stepCount> result {};
    const int preset = static_cast<int>(waveform);
    const bool doubled = (preset & 1) != 0;
    const int shape = preset / 2;
    const int period = doubled ? stepCount / 2 : stepCount;
    for (int step = 0; step < stepCount; ++step)
    {
        const int local = step % period;
        const float phase = static_cast<float>(local)
                          / static_cast<float>(period);
        float value = 0.0f;
        if (shape == 0)
            value = static_cast<float>(local) / static_cast<float>(period - 1);
        else if (shape == 1)
            value = 1.0f - static_cast<float>(local)
                          / static_cast<float>(period - 1);
        else if (shape == 2)
            value = 0.5f + 0.5f * std::sin(
                juce::MathConstants<float>::twoPi * phase);
        else if (shape == 3)
            value = 1.0f - std::abs(2.0f * phase - 1.0f);
        else if (shape == 4)
            value = phase < 0.25f ? 1.0f : 0.0f;
        else if (shape == 5)
            value = phase < 0.50f ? 1.0f : 0.0f;
        else
            value = phase < 0.75f ? 1.0f : 0.0f;
        result[static_cast<size_t>(step)] = bipolar
            ? juce::jlimit(0.0f, 1.0f, value)
            : 0.5f + 0.5f * juce::jlimit(0.0f, 1.0f, value);
    }
    return result;
}
}
