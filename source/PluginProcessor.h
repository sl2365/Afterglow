#pragma once

#include <JuceHeader.h>
#include "AfterglowSequencer.h"
#include "SequencerTrigger.h"
#include "TemplateEnvelope.h"
#include "AfterglowWetFreeze.h"
#include "AfterglowCycleReverse.h"
#include "SharedThemeStore.h"
#include <array>
#include <optional>

class AfterglowAudioProcessor final : public juce::AudioProcessor,
                                      private juce::AsyncUpdater, private juce::Timer
{
public:
    AfterglowAudioProcessor();
    ~AfterglowAudioProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    using juce::AudioProcessor::processBlock;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed(juce::AudioBuffer<float>&,
                              juce::MidiBuffer&) override;
    bool isBusesLayoutSupported(const BusesLayout&) const override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    juce::AudioProcessorParameter* getBypassParameter() const override { return parameters.getParameter("bypass"); }
    double getTailLengthSeconds() const override;
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    // Instance-only UI flags: bit 0 = open, bit 1 = ENV, bits 2–3 = bank.
    int getEditorLowerPanelState() const noexcept { return editorLowerPanelState.load(std::memory_order_relaxed); }
    void setEditorLowerPanelState(int state) noexcept
    {
        if (state >= 0 && state < 4 * afterglow::sequencer::bankCount)
            editorLowerPanelState.store(state, std::memory_order_relaxed);
    }
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    juce::AudioProcessorValueTreeState parameters;
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    static juce::File getDataDirectory();
    static juce::File getSettingsDirectory();
    static juce::File getPresetsDirectory();
    static juce::File getSequencesDirectory();
    juce::Result savePresetToFile(const juce::File&);
    juce::Result loadPresetFromFile(const juce::File&);
    juce::File getCurrentPresetFile() const;
    std::optional<float> getSavedParameterValue(
        const juce::String& parameterId) const;
    struct SequencerDisplaySteps { int sequence; int gate; };
    SequencerDisplaySteps getSequencerDisplaySteps(int bank) const noexcept
    {
        const auto snapshot = sequencerDisplaySteps.load(std::memory_order_relaxed);
        return { static_cast<int>((snapshot >> (6 * bank)) & 63u) - 1,
                 static_cast<int>((snapshot >> 18) & 63u) - 1 };
    }
    bool addEnvelopeTarget(int choice);
    void removeEnvelopeTarget(int slot);
    bool isEnvelopeTargetAssigned(int choice) const noexcept;
    juce::Colour envelopeColour() const noexcept { return afterglowTheme::colour(sharedTheme().palette, afterglowTheme::envelopeTrace); }
    std::array<std::uint32_t, afterglow::envelope::historySize> envelopeDisplay() const noexcept;
    bool isEnvelopeEffective() const noexcept
    {
        const auto stamp=lastProcessBlockMs.load(std::memory_order_relaxed);
        return !lastCallbackWasBypassed.load(std::memory_order_relaxed) && envEffective.load(std::memory_order_relaxed) && stamp!=0
            && juce::Time::getMillisecondCounter()-stamp<=250u;
    }
    bool isEnvelopeExternalSelected() const noexcept
    {
        const auto stamp = lastProcessBlockMs.load(std::memory_order_relaxed);
        if (stamp == 0 || juce::Time::getMillisecondCounter() - stamp > 250u
            || lastCallbackWasBypassed.load(std::memory_order_relaxed))
            return load(envControls[7]) >= 0.5f;
        return envExternalSelected.load(std::memory_order_relaxed);
    }
    bool isEnvelopeExternalAvailable() const noexcept { return envExternalAvailable.load(std::memory_order_relaxed); }
    struct TargetHighlights
    {
        afterglow::sequencer::TargetLayout::Owners sequencerOwners {};
        std::array<bool, afterglow::sequencer::targets.size()+1> envelopeOwners {};
    };
    TargetHighlights getTargetHighlights() const noexcept;
    int assignedSequencerBank(int targetChoice) const noexcept;
    dca::targetOwnership::DropPlan planSequencerTargetDrop(int targetChoice, int bank) const noexcept;
    bool commitSequencerTargetDrop(int targetChoice, int bank, dca::targetOwnership::Location expectedOwner);
    void randomiseSequencerTargets(int bank);
    void removeSequencerTarget(int bank, int slot);
    juce::Colour sequencerColour(int bank) const noexcept
    { return afterglowTheme::colour(sharedTheme().palette, afterglowTheme::sequencerRole(bank)); }
    std::optional<float> getSequencerAnimatedNormalised(
        const juce::String& parameterId) const noexcept;
    int getEditorZoomPercent() const noexcept
    {
        return editorZoomPercent.load(std::memory_order_relaxed);
    }
    void setEditorZoomPercent(int percent) noexcept
    {
        editorZoomPercent.store(juce::jlimit(75, 300, percent),
                                std::memory_order_relaxed);
    }
    // Global live theme, shared by every editor, independent of host/preset state.
    afterglowTheme::Palette& componentPalette() noexcept { return sharedTheme().palette; }
    juce::File& componentThemeFile() noexcept { return sharedTheme().association; }
    const juce::File& componentThemeSettings() const noexcept { return sharedTheme().settings; }
    void componentThemeChanged() { sharedTheme().changed(); }
    void flushComponentTheme() { sharedTheme().flush(); }
    void serviceComponentTheme(bool forcePoll=false) { sharedTheme().service(forcePoll); }
    std::uint64_t componentThemeRevision() const noexcept { return sharedTheme().revision(); }
    bool isMidiLearnTarget(const juce::String& id) const;
    void nudgeSequencerPattern(bool gates, int displacement, int bank = 0);
    static juce::Array<juce::File> listUserSequences();
    int getSelectedWaveform(int bank = 0) const { const juce::ScopedLock lock(midiStateLock); return selectedWaveforms[static_cast<size_t>(bank)]; }
    juce::File getSelectedUserSequence(int bank = 0) const { const juce::ScopedLock lock(midiStateLock); return selectedUserSequences[static_cast<size_t>(bank)]; }
    void selectWaveform(int index, bool force = false, int bank = 0);
    bool selectUserSequence(const juce::File&, bool force = false, int bank = 0);
    void armMidiLearn(const juce::String& id);
    void cancelMidiLearn();
    void clearMidiLearn(const juce::String& id);
    int getMidiLearnCC(const juce::String& id) const;
    juce::String getArmedMidiLearn() const
    {
        const juce::ScopedLock lock(midiStateLock);
        return midiArmedId;
    }

private:
    static afterglowTheme::SharedThemeStore& sharedTheme();
    std::atomic<int> editorLowerPanelState { -1 };
    static constexpr int stateSchemaVersion = 49;
    static constexpr int delayChannelCount = 2;
    static constexpr int delayModeCount = 22;
    static constexpr int distortionTypeCount = 17;
    static constexpr size_t multiTapCount = 4;
    static constexpr size_t distortionCombBufferSize = 96;
    static constexpr int diffusionStageCount = 4;
    static constexpr int diffusionBankCount = 4;
    static constexpr size_t ghostHilbertStages = 4;
    static constexpr size_t phaserStageCount = 12;
    static constexpr double maximumDelaySeconds = 16.0;
    static constexpr double maximumDiffusionSeconds = maximumDelaySeconds;
    static constexpr float maximumFeedback = 2.0f;

    using LinearSmoother = juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>;

    struct DigitalDelayState
    {
        float previousDelaySamples = 1.0f;
        float targetDelaySamples = 1.0f;
        float requestedDelaySamples = 1.0f;
        float crossfade = 1.0f;
    };

    struct TapeTransportState
    {
        float delaySamples = 1.0f;
        float velocitySamplesPerSecond = 0.0f;
    };

    struct AllpassState
    {
        float previousInput = 0.0f;
        float previousOutput = 0.0f;
    };

    struct RandomModulator
    {
        uint32_t noiseState = 1u;
        float value = 0.0f;
        float target = 0.0f;
        float step = 0.0f;
        int samplesRemaining = 0;
    };

    using HilbertPath = std::array<AllpassState, ghostHilbertStages>;

    struct ParameterPointers
    {
        std::atomic<float>* timeL = nullptr;
        std::atomic<float>* timeR = nullptr;
        std::atomic<float>* echoOffset = nullptr;
        std::atomic<float>* link = nullptr;
        std::atomic<float>* syncL = nullptr;
        std::atomic<float>* syncR = nullptr;
        std::atomic<float>* timingFamilyL = nullptr;
        std::atomic<float>* timingFamilyR = nullptr;
        std::atomic<float>* timingFamilyMulti = nullptr;
        std::atomic<float>* duckExternal = nullptr;
        std::atomic<float>* pingPong = nullptr;
        std::atomic<float>* delayStyle = nullptr;
        std::atomic<float>* divisionL = nullptr;
        std::atomic<float>* divisionR = nullptr;
        std::atomic<float>* multiTap = nullptr;
        std::atomic<float>* multiTapSync = nullptr;
        std::array<std::atomic<float>*, multiTapCount> tapTime {};
        std::array<std::atomic<float>*, multiTapCount> tapDivision {};
        std::array<std::atomic<float>*, multiTapCount> tapPan {};
        std::array<std::atomic<float>*, multiTapCount> tapLevel {};
        std::array<std::atomic<float>*, multiTapCount> tapEnabled {};
        std::atomic<float>* feedback = nullptr;
        std::atomic<float>* cross = nullptr;
        std::atomic<float>* spread = nullptr;
        std::atomic<float>* duck = nullptr;
        std::atomic<float>* duckAttack = nullptr;
        std::atomic<float>* duckRelease = nullptr;
        std::atomic<float>* diffusionAmount = nullptr;
        std::atomic<float>* diffusionSize = nullptr;
        std::atomic<float>* modulationAmount = nullptr;
        std::atomic<float>* modulationRate = nullptr;
        std::atomic<float>* pitchShift = nullptr;
        std::atomic<float>* pitchDetune = nullptr;
        std::atomic<float>* ghostShift = nullptr;
        std::atomic<float>* ghostDetune = nullptr;
        std::atomic<float>* phaserResonance = nullptr;
        std::atomic<float>* phaserStages = nullptr;
        std::atomic<float>* pitchMix = nullptr;
        std::atomic<float>* mix = nullptr;
        std::atomic<float>* lowCut = nullptr;
        std::atomic<float>* highCut = nullptr;
        std::atomic<float>* output = nullptr;
        std::atomic<float>* bypass = nullptr;
        std::atomic<float>* freeze = nullptr;
        std::atomic<float>* freezeToggle = nullptr;
        std::atomic<float>* freezeBuffer = nullptr;
        std::atomic<float>* freezeTime = nullptr;
        std::atomic<float>* freezeSync = nullptr;
        std::atomic<float>* mode = nullptr;
        std::atomic<float>* distortionType = nullptr;
        std::atomic<float>* drive = nullptr;
        std::atomic<float>* age = nullptr;
        std::atomic<float>* wow = nullptr;
        std::atomic<float>* flutter = nullptr;
        std::atomic<float>* twinTapeSpeed1 = nullptr;
        std::atomic<float>* twinTapeSpeed2 = nullptr;
        std::atomic<float>* twinTapeAge1 = nullptr;
        std::atomic<float>* twinTapeShine1 = nullptr;
        std::atomic<float>* twinTapeAge2 = nullptr;
        std::atomic<float>* twinTapeShine2 = nullptr;
        std::atomic<float>* twinTapeGain1 = nullptr;
        std::atomic<float>* twinTapeGain2 = nullptr;
        std::atomic<float>* cycleFadeIn = nullptr;
        std::atomic<float>* cycleFadeOut = nullptr;
        std::atomic<float>* cycleOverlap = nullptr;
        std::atomic<float>* cyclePan = nullptr;
        std::atomic<float>* sequencerEnabled = nullptr;
        std::atomic<float>* sequencerHostSync = nullptr;
        std::atomic<float>* sequencerRate = nullptr;
        std::atomic<float>* sequencerStart = nullptr;
        std::atomic<float>* sequencerEnd = nullptr;
        std::atomic<float>* sequencerDirection = nullptr;
        std::atomic<float>* sequencerDirectionMode = nullptr;
        std::atomic<float>* sequencerBipolar = nullptr;
        std::atomic<float>* sequencerUnipolarNegative = nullptr;
        std::atomic<float>* sequencerAttack = nullptr;
        std::atomic<float>* sequencerRelease = nullptr;
        std::atomic<float>* sequencerPeak = nullptr;
        std::atomic<float>* sequencerMove = nullptr;
        std::atomic<float>* sequencerGateShortLength = nullptr;
        std::atomic<float>* sequencerGateLongLength = nullptr;
        std::atomic<float>* sequencerGateAttack = nullptr;
        std::atomic<float>* sequencerGateRelease = nullptr;
        std::atomic<float>* sequencerGateMode = nullptr;
        std::array<std::atomic<float>*, afterglow::sequencer::stepCount>
            sequencerSteps {};
        std::array<std::atomic<float>*, afterglow::sequencer::stepCount>
            sequencerGateSteps {};
        std::array<std::atomic<float>*, afterglow::sequencer::targetSlotCount>
            sequencerTargets {};
        std::array<std::atomic<float>*, afterglow::sequencer::targetSlotCount>
            sequencerTargetEnabled {};
        std::array<std::atomic<float>*, afterglow::sequencer::targetSlotCount>
            sequencerTargetDepth {};
        std::array<std::atomic<float>*, afterglow::sequencer::targetSlotCount> sequencerTargetPhase {};
    } raw;
    std::array<ParameterPointers, afterglow::sequencer::bankCount - 1> extraBanks {};
    std::atomic<float>* masterSequencerEnabled = nullptr;
    const ParameterPointers& bankPointers(int bank) const noexcept
    { return bank == 0 ? raw : extraBanks[static_cast<size_t>(bank - 1)]; }



    void bindParameterPointers();
    void setSavedParameterState(const juce::ValueTree&);
    void initialiseSmoother(LinearSmoother&, float value);
    void setDigitalDelayTarget(int channel, float delaySamples);
    float advanceTapeIITransport(TapeTransportState&, float targetDelaySamples) noexcept;
    float advanceColourTransport(TapeTransportState&, float targetDelaySamples) noexcept;
    void resetTapeIIState() noexcept;
    void resetColourState() noexcept;
    void resetTwinTapeState() noexcept;
    void resetProcessingState() noexcept;
    void resetCycleReverseState() noexcept;
    float readDelaySample(int channel, float delaySamples) const;
    float readColourDelaySample(int channel, float delaySamples) const;
    float readDigitalDelay(int channel, float modulationSamples);
    float readPitchDelay(int channel, float delaySamples,
                         float pitchRatio) noexcept;
    float readPitchDelayWithPhase(int channel, float delaySamples,
                                  float pitchRatio,
                                  std::array<float, delayChannelCount>& phaseState) noexcept;
    float readGrainDelayWithPhase(
        int channel, float delaySamples, float pitchRatio,
        float grainWindowSamples, float scatterSamples,
        std::array<float, delayChannelCount>& phaseState) noexcept;
    float readReversePitchDelay(int channel, float spliceSamples,
                                float pitchRatio) noexcept;
    float readReversePitchDelayWithPhase(
        int channel, float spliceSamples, float pitchRatio,
        std::array<float, delayChannelCount>& phaseState,
        bool emphasiseShortSplices = false) noexcept;
    float processDiffusion(float sample, int channel, float amount,
                           float spanSamples, int bank) noexcept;
    float processGhostFrequencyShift(float sample, int channel) noexcept;
    float processGhostFrequencyShift(float sample, int channel,
                                     HilbertPath&, HilbertPath&) noexcept;
    void updateGhostOscillatorIncrements(float shiftHz,
                                         float detuneHz) noexcept;
    void advanceGhostOscillators() noexcept;
    void resetGhostState() noexcept;
    void resetLoFiState() noexcept;
    void resetCrystalState() noexcept;
    void resetPhaserState() noexcept;
    void resetGranularModeState() noexcept;
    float nextRandomModulation(RandomModulator&, float rateHz) noexcept;
    static float nextNoiseSample(uint32_t& state) noexcept;
    static float processAllpass(float sample, float coefficient,
                                AllpassState& state) noexcept;
    void handleAsyncUpdate() override;
    void loadDefaultInterfacePreferences();
    void installInitPreset();
    static float load(const std::atomic<float>*) noexcept;
    static float onePoleCoefficient(float cutoffHz, double sampleRate) noexcept;
    static float envelopeCoefficient(float timeMs, double sampleRate) noexcept;
    static float applyInputDrive(float sample, float amount,
                                 int distortionType) noexcept;
    float processDistortionType(float sample, float amount, int channel,
                                int distortionType) noexcept;
    float processRectifyDrive(float sample, float amount, int channel) noexcept;
    float processCrackleDrive(float sample, float amount, int channel) noexcept;
    float processLightningDrive(float sample, float amount, int channel) noexcept;
    float processAmpDrive(float sample, float amount, int channel) noexcept;
    float processBumpyDrive(float sample, float amount, int channel) noexcept;
    float processAsymmetricalDrive(float sample, float amount,
                                   int channel) noexcept;
    float processRazorDrive(float sample, float amount, int channel) noexcept;
    float processPixelatedDrive(float sample, float amount,
                                int channel) noexcept;
    float processCombDrive(float sample, float amount, int channel) noexcept;
    float processStressedDrive(float sample, float amount,
                               int channel) noexcept;
    float processSamuraiDrive(float sample, float amount, int channel) noexcept;
    float processFreshDrive(float sample, float amount, int channel) noexcept;
    static float processHardClipDrive(float sample, float amount) noexcept;
    float processFuzzDrive(float sample, float amount, int channel) noexcept;
    void resetDistortionState() noexcept;
    static float applyFeedbackSaturation(float sample, float headroom) noexcept;
    static void applyOutputSafety(float& left, float& right) noexcept;
    static float sanitiseSample(float sample, float limit) noexcept;
    juce::Result completeCompatibleState(juce::ValueTree&, bool hostState);
    void restoreSequenceSelection(const juce::ValueTree&);
    afterglow::sequencer::TargetLayout sequencerTargetLayout() const noexcept;
    static bool validateSequencerTargetState(const juce::ValueTree&);
    void setSequencerTargetValue(const juce::String& id, float value);
    bool isSequencerTargetAssigned(int targetChoice) const noexcept;
    float applySequencerFrames(int targetChoice, float baseValue,
        const std::array<afterglow::sequencer::ModulationFrame, afterglow::sequencer::bankCount>& frames,
        juce::RangedAudioParameter* valueParameter = nullptr) const noexcept;

    juce::AudioBuffer<float> delayBuffer;
    afterglow::cycleReverse::History cycleHistory;
    afterglow::cycleReverse::Transport cycleTransport;
    std::array<afterglow::cycleReverse::Voice, delayChannelCount> cycleStereoVoices;
    std::array<afterglow::cycleReverse::Voice, multiTapCount> cycleTapVoices;
    bool cycleTapRunning = false;
    std::array<juce::AudioBuffer<float>, diffusionStageCount>
        diffusionStageBuffer;
    afterglow::freeze::WetFreeze wetFreeze;
    afterglow::freeze::FreezeDuration freezeDuration;
    std::atomic<uint32_t> freezeGeneration { 1 }, freezeExpiredGeneration { 0 };
    bool previousFreezeRequest = false;
    int writePosition = 0;
    std::array<int, diffusionStageCount> diffusionWritePosition {};
    std::atomic<uint32_t> lastProcessBlockMs { 0 };
    std::atomic<bool> lastCallbackWasBypassed { false };
    using BankClock = dca::sequencerTrigger::Clock;
    dca::sequencerTrigger::MidiPhraseTracker midiPhrases;
    dca::sequencerTrigger::EnvelopeEdges envTriggerEdges;
    afterglow::envelope::Detector envDetector;
    std::array<std::atomic<float>*, 8> envControls {};
    std::array<std::atomic<float>*, afterglow::envelope::slotCount> envChoices {}, envDepths {}, envEnabledSlots {};
    std::array<float, afterglow::sequencer::targets.size()+1> envAmounts {};
    std::array<std::atomic<std::uint32_t>, afterglow::envelope::historySize> envHistory {};
    std::atomic<unsigned> envHistoryWrite { 0 };
    std::atomic<bool> envEffective { false }, envExternalAvailable { false }, envExternalSelected { false };
    unsigned envHistoryCounter = 0;
    float envBlockLevel = 0.0f, envDetectedPeak = 0.0f;
    // Audio-thread-only cache; invalidated on processing reset/sample rate change.
    std::array<float, 5> envCoefficientSettings { -1000, -1, -1, -1, -1 };
    float envGain = 1, envAttackCoefficient = 0, envReleaseCoefficient = 0;
    float envHPCoefficient = 0, envLPCoefficient = 0;
    bool envLastExternal = false, envWasActive = false;
    void resetEnvelopeState() noexcept;
    std::array<BankClock, afterglow::sequencer::bankCount> bankClocks {};
    // Four six-bit fields (three banks and Gate); zero denotes no active step.
    std::atomic<std::uint32_t> sequencerDisplaySteps { 0 };
    std::array<afterglow::sequencer::ModulationFrame, afterglow::sequencer::bankCount> previousFrames {};
    afterglow::sequencer::GateRouteEnvelopes sequencerGateEnvelopes;
    std::array<juce::RangedAudioParameter*, afterglow::sequencer::targets.size()>
        sequencerTargetParameters {};
    std::array<int, afterglow::sequencer::targets.size()> sequencerSelectorChoiceCounts {};
    mutable std::array<std::atomic<float>, afterglow::sequencer::targets.size()>
        sequencerAnimatedNormalised {};

    std::array<juce::RangedAudioParameter*, 2 + multiTapCount>
        sequencerTimeDivisionParameters {};
    int currentMode = 0;
    int currentDistortionType = 0;
    int previousDistortionType = 0;
    double currentSampleRate = 44100.0;

    std::array<DigitalDelayState, delayChannelCount> digitalDelay;
    std::array<TapeTransportState, delayChannelCount> tapeIITransport;
    std::array<TapeTransportState, multiTapCount> multiTapTapeIITransport;
    std::array<TapeTransportState, delayChannelCount> colourTransport;
    std::array<std::array<TapeTransportState, delayChannelCount>, multiTapCount>
        multiTapColourTransport;
    std::array<TapeTransportState, delayChannelCount>
        twinTapeReverseTransport;
    float digitalCrossfadeStep = 1.0f;
    LinearSmoother tapeDelayL;
    LinearSmoother tapeDelayR;
    LinearSmoother multiTapBlend;
    std::array<LinearSmoother, multiTapCount> multiTapDelayValue;
    std::array<LinearSmoother, multiTapCount> multiTapPanValue;
    std::array<LinearSmoother, multiTapCount> multiTapLevelValue;
    std::array<LinearSmoother, multiTapCount> multiTapEnabledValue;
    LinearSmoother multiTapLowpassCoefficientValue;
    LinearSmoother multiTapHighpassCoefficientValue;
    LinearSmoother multiTapHeadroomValue;
    LinearSmoother digitalModeBlend;
    LinearSmoother tapeModeBlend;
    LinearSmoother bbdModeBlend;
    LinearSmoother hifiModeBlend;
    LinearSmoother ghostModeBlend;
    LinearSmoother pitchModeBlend;
    LinearSmoother reversePitchModeBlend;
    LinearSmoother lofiModeBlend;
    LinearSmoother crystalModeBlend;
    LinearSmoother phaserModeBlend;
    LinearSmoother lushPitchModeBlend;
    LinearSmoother chromeTapeModeBlend;
    LinearSmoother analogModeBlend;
    LinearSmoother chaosModeBlend;
    LinearSmoother pureReverseModeBlend;
    LinearSmoother reverseChaosModeBlend;
    LinearSmoother reverseForwardModeBlend;
    LinearSmoother tapeIIModeBlend;
    LinearSmoother colourModeBlend;
    LinearSmoother twinTapeModeBlend;
    LinearSmoother grainModeBlend;
    LinearSmoother cycleModeBlend;
    LinearSmoother cyclePanValue;

    LinearSmoother feedbackValue;
    LinearSmoother echoOffsetValue;
    LinearSmoother crossValue;
    LinearSmoother pingPongValue;
    LinearSmoother ratioStyleValue;
    LinearSmoother spreadValue;
    LinearSmoother duckAmountValue;
    LinearSmoother duckAttackCoefficientValue;
    LinearSmoother duckReleaseCoefficientValue;
    LinearSmoother diffusionAmountValue;
    LinearSmoother diffusionSizeValue;
    LinearSmoother modulationAmountValue;
    LinearSmoother modulationRateValue;
    LinearSmoother pitchRatioL;
    LinearSmoother pitchRatioR;
    LinearSmoother detuneRatioL;
    LinearSmoother detuneRatioR;
    LinearSmoother phaserResonanceValue;
    LinearSmoother phaserStageValue;
    LinearSmoother pitchMixValue;
    LinearSmoother mixValue;
    LinearSmoother outputGainValue;
    LinearSmoother bypassValue;
    LinearSmoother driveValue;
    LinearSmoother distortionTypeCrossfade;
    LinearSmoother ageValue;
    LinearSmoother wowDepthValue;
    LinearSmoother flutterDepthValue;
    LinearSmoother lowpassCoefficientValue;
    LinearSmoother highpassCoefficientValue;
    LinearSmoother tapeLowpassCoefficientValue;
    LinearSmoother tapeHighpassCoefficientValue;
    LinearSmoother tapeIILowpassCoefficientValue;
    LinearSmoother tapeIIHighpassCoefficientValue;
    LinearSmoother colourLowpassCoefficientValue;
    LinearSmoother colourHighpassCoefficientValue;
    std::array<LinearSmoother, delayChannelCount> twinTapeSpeedValue;
    std::array<LinearSmoother, delayChannelCount> twinTapeReverseValue;
    std::array<LinearSmoother, delayChannelCount> twinTapeAgeValue;
    std::array<LinearSmoother, delayChannelCount> twinTapeShineCoefficientValue;
    std::array<LinearSmoother, delayChannelCount> twinTapeGainValue;
    LinearSmoother chromeTapeLowpassCoefficientValue;
    LinearSmoother chromeTapeHighpassCoefficientValue;
    LinearSmoother hifiLowpassCoefficientValue;
    LinearSmoother hifiHighpassCoefficientValue;
    LinearSmoother ghostLowpassCoefficientValue;
    LinearSmoother ghostHighpassCoefficientValue;
    LinearSmoother lofiLowpassCoefficientValue;
    LinearSmoother lofiHighpassCoefficientValue;
    LinearSmoother crystalAgeLowpassCoefficientValue;
    std::array<LinearSmoother, delayChannelCount> bbdLowpassCoefficientValue;
    std::array<LinearSmoother, delayChannelCount> bbdHighpassCoefficientValue;
    std::array<LinearSmoother, delayChannelCount> analogLowpassCoefficientValue;
    std::array<LinearSmoother, delayChannelCount> analogHighpassCoefficientValue;

    std::array<float, delayChannelCount> lowpassState {};
    std::array<float, delayChannelCount> highpassState {};
    std::array<float, delayChannelCount> highpassInput {};
    std::array<float, delayChannelCount> tapeLowpassState {};
    std::array<float, delayChannelCount> tapeLowpassState2 {};
    std::array<float, delayChannelCount> tapeHighpassState {};
    std::array<float, delayChannelCount> tapeHighpassInput {};
    std::array<float, delayChannelCount> tapeIILowpassState {};
    std::array<float, delayChannelCount> tapeIILowpassState2 {};
    std::array<float, delayChannelCount> tapeIIHighpassState {};
    std::array<float, delayChannelCount> tapeIIHighpassInput {};
    std::array<float, delayChannelCount> colourLowpassState {};
    std::array<float, delayChannelCount> colourLowpassState2 {};
    std::array<float, delayChannelCount> colourHighpassState {};
    std::array<float, delayChannelCount> colourHighpassInput {};
    std::array<std::array<float, delayChannelCount>, delayChannelCount>
        twinTapeLowpassState {};
    std::array<float, delayChannelCount> chromeTapeLowpassState {};
    std::array<float, delayChannelCount> chromeTapeLowpassState2 {};
    std::array<float, delayChannelCount> chromeTapeHighpassState {};
    std::array<float, delayChannelCount> chromeTapeHighpassInput {};
    std::array<float, delayChannelCount> bbdLowpassState {};
    std::array<float, delayChannelCount> bbdLowpassState2 {};
    std::array<float, delayChannelCount> bbdHighpassState {};
    std::array<float, delayChannelCount> bbdHighpassInput {};
    std::array<float, delayChannelCount> analogLowpassState {};
    std::array<float, delayChannelCount> analogLowpassState2 {};
    std::array<float, delayChannelCount> analogHighpassState {};
    std::array<float, delayChannelCount> analogHighpassInput {};
    std::array<float, delayChannelCount> hifiLowpassState {};
    std::array<float, delayChannelCount> hifiHighpassState {};
    std::array<float, delayChannelCount> hifiHighpassInput {};
    std::array<float, delayChannelCount> ghostLowpassState {};
    std::array<float, delayChannelCount> ghostHighpassState {};
    std::array<float, delayChannelCount> ghostHighpassInput {};
    std::array<float, delayChannelCount> lofiLowpassState {};
    std::array<float, delayChannelCount> lofiLowpassState2 {};
    std::array<float, delayChannelCount> lofiHighpassState {};
    std::array<float, delayChannelCount> lofiHighpassInput {};
    std::array<float, delayChannelCount> crystalLowpassState {};
    std::array<float, delayChannelCount> crystalHighpassState {};
    std::array<float, delayChannelCount> crystalHighpassInput {};
    std::array<std::array<float, 4>, delayChannelCount> crystalAgeLowpassState {};
    std::array<float, delayChannelCount> digitalTriangleState {};
    std::array<float, delayChannelCount> crystalTriangleState {};
    std::array<std::array<float, delayChannelCount>, multiTapCount>
        multiTapDigitalTriangleState {};
    std::array<std::array<float, delayChannelCount>, multiTapCount>
        multiTapCrystalTriangleState {};
    std::array<std::array<float, delayChannelCount>, 2>
        reverseForwardLowpassState {};
    std::array<std::array<float, delayChannelCount>, 2>
        reverseForwardHighpassState {};
    std::array<std::array<float, delayChannelCount>, 2>
        reverseForwardHighpassInput {};
    std::array<std::array<AllpassState, phaserStageCount>, delayChannelCount>
        phaserAllpassState {};
    std::array<float, delayChannelCount> phaserFeedbackState {};
    std::array<float, delayChannelCount> rectifyPreviousInput {};
    std::array<float, delayChannelCount> rectifyPreviousOutput {};
    std::array<float, delayChannelCount> crackleBurst {};
    std::array<float, delayChannelCount> cracklePreviousInput {};
    std::array<float, delayChannelCount> cracklePreviousOutput {};
    std::array<float, delayChannelCount> lightningPreviousInput {};
    std::array<float, delayChannelCount> lightningPreviousOutput {};
    std::array<float, delayChannelCount> ampLowpassState {};
    std::array<float, delayChannelCount> ampPreviousInput {};
    std::array<float, delayChannelCount> ampPreviousOutput {};
    std::array<float, delayChannelCount> bumpyToneState {};
    std::array<float, delayChannelCount> bumpyPreviousInput {};
    std::array<float, delayChannelCount> bumpyPreviousOutput {};
    std::array<float, delayChannelCount> asymmetricalPreviousInput {};
    std::array<float, delayChannelCount> asymmetricalPreviousOutput {};
    std::array<float, delayChannelCount> razorToneState {};
    std::array<float, delayChannelCount> razorPreviousInput {};
    std::array<float, delayChannelCount> razorPreviousOutput {};
    std::array<float, delayChannelCount> pixelatedHeldSample {};
    std::array<float, delayChannelCount> pixelatedPhase {};
    std::array<std::array<float, distortionCombBufferSize>, delayChannelCount>
        distortionCombBuffer {};
    std::array<size_t, delayChannelCount> distortionCombWritePosition {};
    std::array<float, delayChannelCount> distortionCombDampingState {};
    std::array<float, delayChannelCount> stressedPreviousInput {};
    std::array<float, delayChannelCount> stressedPreviousOutput {};
    std::array<float, delayChannelCount> samuraiToneState {};
    std::array<float, delayChannelCount> samuraiPreviousInput {};
    std::array<float, delayChannelCount> samuraiPreviousOutput {};
    std::array<float, delayChannelCount> freshToneState {};
    std::array<float, multiTapCount> multiTapLowpassState {};
    std::array<float, multiTapCount> multiTapLowpassState2 {};
    std::array<float, multiTapCount> multiTapHighpassState {};
    std::array<float, multiTapCount> multiTapHighpassInput {};
    std::array<HilbertPath, delayChannelCount> ghostHilbertA {};
    std::array<HilbertPath, delayChannelCount> ghostHilbertB {};
    std::array<std::array<HilbertPath, delayChannelCount>, multiTapCount>
        multiTapGhostHilbertA {};
    std::array<std::array<HilbertPath, delayChannelCount>, multiTapCount>
        multiTapGhostHilbertB {};
    std::array<uint32_t, delayChannelCount> bbdNoiseState { 0x9e3779b9u, 0x243f6a88u };
    std::array<uint32_t, delayChannelCount> hifiNoiseState { 0xb7e15162u, 0x8aed2a6bu };
    std::array<uint32_t, delayChannelCount> colourNoiseState { 0x51ed270bu, 0x2f6e2b1du };
    std::array<std::array<uint32_t, delayChannelCount>, delayChannelCount>
        twinTapeNoiseState {{
            { 0x4f1bbcdcu, 0x7a2d6e93u },
            { 0x91e10da5u, 0xc3a5c85cu }
        }};
    std::array<std::array<RandomModulator, delayChannelCount>, delayChannelCount>
        twinTapeAgeModulation {};
    std::array<uint32_t, delayChannelCount> lofiNoiseState { 0x85ebca6bu, 0xc2b2ae35u };
    std::array<uint32_t, delayChannelCount> crackleNoiseState { 0xa511e9b3u, 0x63d83595u };
    std::array<uint32_t, delayChannelCount> lightningNoiseState { 0x27d4eb2du, 0x165667b1u };
    std::array<uint32_t, delayChannelCount> pixelatedNoiseState { 0x94d049bbu, 0x369dea0fu };
    std::array<uint32_t, delayChannelCount> analogNoiseState { 0xd3a2646cu, 0xfd7046c5u };
    std::array<uint32_t, multiTapCount> multiTapNoiseState
    {
        0x6a09e667u, 0xbb67ae85u, 0x3c6ef372u, 0xa54ff53au
    };
    std::array<RandomModulator, delayChannelCount> lofiSlowModulation;
    std::array<RandomModulator, delayChannelCount> lofiScrapeModulation;
    std::array<RandomModulator, delayChannelCount> chaosTimeModulation;
    std::array<RandomModulator, delayChannelCount> chaosPitchModulation;

    double wowPhase = 0.0;
    double flutterPhase = 0.0;
    double modulationPhase = 0.0;
    double grainMotionPhase = 0.0;
    double crystalPhase = 0.0;
    double diffusionPhaseA = 0.0;
    double diffusionPhaseB = 0.0;
    std::array<float, delayChannelCount> pitchPhase { 0.0f, 0.0f };
    std::array<float, delayChannelCount> grainPhase { 0.0f, 0.25f };
    std::array<float, delayChannelCount> reversePitchPhase { 0.0f, 0.0f };
    std::array<float, delayChannelCount> pureReversePhase { 0.0f, 0.0f };
    std::array<float, delayChannelCount> reverseForwardPhase { 0.0f, 0.0f };
    std::array<float, delayChannelCount> chaosPhase { 0.0f, 0.0f };
    std::array<float, delayChannelCount> reverseChaosPhase { 0.0f, 0.0f };
    std::array<std::array<float, delayChannelCount>, delayChannelCount>
        twinTapeForwardPhase {};
    std::array<std::array<float, delayChannelCount>, delayChannelCount>
        twinTapeReversePhase {};
    std::array<double, delayChannelCount> twinTapeAgePhase { 0.0, 0.37 };
    std::array<float, delayChannelCount> lushPitchShiftPhase { 0.0f, 0.0f };
    std::array<float, delayChannelCount> lushPitchDetunePhase { 0.25f, 0.75f };
    std::array<float, delayChannelCount> lushPitchShimmerPhase
        { 0.50f, 0.00f };
    std::array<std::array<float, delayChannelCount>, multiTapCount>
        multiTapPitchPhase {};
    std::array<std::array<float, delayChannelCount>, multiTapCount>
        multiTapGrainPhase
    {{
        { 0.00f, 0.25f }, { 0.19f, 0.44f },
        { 0.38f, 0.63f }, { 0.57f, 0.82f }
    }};
    std::array<std::array<float, delayChannelCount>, multiTapCount>
        multiTapReversePitchPhase {};
    std::array<std::array<float, delayChannelCount>, multiTapCount>
        multiTapPureReversePhase {};
    std::array<std::array<float, delayChannelCount>, multiTapCount>
        multiTapReverseForwardPhase {};
    std::array<std::array<float, delayChannelCount>, multiTapCount>
        multiTapChaosPhase {};
    std::array<std::array<float, delayChannelCount>, multiTapCount>
        multiTapReverseChaosPhase {};
    std::array<std::array<float, delayChannelCount>, multiTapCount>
        multiTapLushShiftPhase {};
    std::array<std::array<float, delayChannelCount>, multiTapCount>
        multiTapLushShimmerPhase
    {{
        { 0.50f, 0.00f }, { 0.50f, 0.00f },
        { 0.50f, 0.00f }, { 0.50f, 0.00f }
    }};
    std::array<std::array<float, delayChannelCount>, multiTapCount>
        multiTapLushDetunePhase
    {{
        { 0.25f, 0.75f }, { 0.25f, 0.75f },
        { 0.25f, 0.75f }, { 0.25f, 0.75f }
    }};
    float pitchWindowSamples = 64.0f;
    std::array<float, delayChannelCount> ghostOscillatorSin {};
    std::array<float, delayChannelCount> ghostOscillatorCos { 1.0f, 1.0f };
    std::array<float, delayChannelCount> ghostOscillatorSinIncrement {};
    std::array<float, delayChannelCount> ghostOscillatorCosIncrement
    { 1.0f, 1.0f };
    float rectifyDcCoefficient = 0.0f;
    float crackleDcCoefficient = 0.0f;
    float lightningDcCoefficient = 0.0f;
    float ampDcCoefficient = 0.0f;
    float ampToneCoefficient = 0.0f;
    float bumpyDcCoefficient = 0.0f;
    float bumpyToneCoefficient = 0.0f;
    float asymmetricalDcCoefficient = 0.0f;
    float razorToneCoefficient = 0.0f;
    float razorDcCoefficient = 0.0f;
    float distortionCombDampingCoefficient = 0.0f;
    float stressedDcCoefficient = 0.0f;
    float samuraiToneCoefficient = 0.0f;
    float samuraiDcCoefficient = 0.0f;
    float freshToneCoefficient = 0.0f;
    float fuzzDcCoefficient = 0.0f;
    float fuzzToneCoefficient = 0.0f;
    std::array<float, delayChannelCount> fuzzToneState {};
    std::array<float, delayChannelCount> fuzzPreviousInput {};
    std::array<float, delayChannelCount> fuzzPreviousOutput {};
    std::array<uint32_t, delayChannelCount> ghostOscillatorSamples {};
    float duckEnvelope = 0.0f;
    mutable juce::CriticalSection savedParameterStateLock;
    juce::ValueTree factoryParameterState;
    juce::ValueTree savedParameterState;
    std::atomic<bool> pendingProcessingReset { false };
    std::array<int, afterglow::sequencer::bankCount> selectedWaveforms { 4, 4, 4 };
    std::array<juce::File, afterglow::sequencer::bankCount> selectedUserSequences;
    static constexpr int midiCCCount = 120; // Channel-mode CCs 120–127 are reserved.
    std::array<std::atomic<std::uint64_t>, midiCCCount> midiIncoming {};
    // First captured position for a restored mapping, even if several CCs
    // arrive before the first timer update. Published before midiIncoming.
    static_assert(std::atomic<int>::is_always_lock_free, "MIDI capture must be lock-free");
    std::array<std::atomic<int>, midiCCCount> midiFirstValue {};
    std::array<std::uint64_t, midiCCCount> midiConsumed {};
    // Mapping state is per processor instance, never shared on disk. Host state
    // callbacks can run outside the message thread; capture never takes this lock.
    mutable juce::CriticalSection midiStateLock;
    std::array<juce::String, midiCCCount> midiMapping {};
    // The audio producer acknowledges a restore before publishing fresh CCs.
    // Old pending events must not reach newly restored assignments.
    std::atomic<unsigned int> midiCaptureGeneration { 0 };
    std::atomic<unsigned int> midiCaptureAcknowledged { 0 };
    static_assert(std::atomic<unsigned int>::is_always_lock_free, "MIDI capture must be lock-free");
    std::atomic<std::uint64_t> midiLatest { 0 };
    std::atomic<bool> midiCaptureEnabled { false };
    std::uint64_t midiSerial = 0; // Audio thread only.
    std::uint64_t midiArmAfter = 0;
    std::uint64_t midiLastDrained = 0;
    juce::String midiArmedId;
    void captureMidiCC(const juce::MidiBuffer&) noexcept;
    void timerCallback() override;
    void updateMidiCapture();
    void dispatchMidiValue(const juce::String& id, int value);
    void writeMidiMappingsToState(juce::ValueTree&) const;
    void restoreMidiMappingsFromState(juce::ValueTree&);
    void notifyMidiMappingChanged();
    std::atomic<int> editorZoomPercent { 100 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AfterglowAudioProcessor)
};
