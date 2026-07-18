#pragma once

#include <JuceHeader.h>
#include "PresetManager.h"

//==============================================================================
/**
    Multi-FX: input → drive → filter → EQ → phaser → chorus → rotary → delay → reverb
    → compressor/limiter → output.
    Companion effects unit for aPathetic Synth, same organ aesthetic / manufacturer.
*/
class APatheticFXAudioProcessor : public juce::AudioProcessor
{
public:
    //==============================================================================
    enum class LfoWaveform
    {
        Sine = 0,
        Saw,
        Square,
        Triangle,
        SampleHold
    };

    /** Modulation destinations — more extensive than the synth LFO.
        New targets are appended so existing preset choice indices stay valid. */
    enum class LfoTarget
    {
        Off = 0,
        FilterCutoff,
        FilterResonance,
        Drive,
        ChorusDepth,
        ChorusMix,
        DelayTime,
        DelayFeedback,
        DelayMix,
        ReverbSize,
        ReverbMix,
        OutputGain,
        PhaserRate,
        PhaserDepth,
        PhaserMix,
        RotarySpeed,
        RotaryDepth,
        RotaryMix,
        EqBass,
        EqMid,
        EqTreble,
        CompThreshold,
        CompRatio,
        CompMakeup
    };

    //==============================================================================
    APatheticFXAudioProcessor();
    ~APatheticFXAudioProcessor() override;

    //==============================================================================
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    //==============================================================================
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    //==============================================================================
    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    //==============================================================================
    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    //==============================================================================
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    //==============================================================================
    juce::AudioProcessorValueTreeState& getAPVTS() { return apvts; }
    PresetManager& getPresetManager() { return presetManager; }

    /** Peak level in dB for GUI meters (approx -100 = silence / -inf). */
    float getInputPeakDb() const noexcept;
    float getOutputPeakDb() const noexcept;

    /** Current LFO 1 / 2 output for the GUI pilot lamps. */
    float getLfoDisplayValue() const noexcept;
    float getLfo2DisplayValue() const noexcept;

    /** Gain reduction in dB (positive = reducing), for the dynamics meter. */
    float getCompGainReductionDb() const noexcept;

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

private:
    //==============================================================================
    static constexpr int maxPhaserStages = 12;

    struct ModulatedParams
    {
        float drive = 0.0f;
        float filterCutoff = 8000.0f;
        float filterResonance = 0.707f;
        float eqBass = 0.0f;    // dB
        float eqMid = 0.0f;     // dB
        float eqTreble = 0.0f;  // dB
        float eqMidFreq = 1000.0f;
        float phaserRate = 0.4f;
        float phaserDepth = 0.7f;
        float phaserFeedback = 0.4f;
        float phaserMix = 0.0f;
        float chorusRate = 0.5f;
        float chorusDepth = 0.4f;
        float chorusMix = 0.0f;
        float rotarySpeed = 0.0f;
        float rotaryAccel = 0.4f;
        float rotaryDepth = 0.65f;
        float rotaryBalance = 0.55f;
        float rotaryMix = 0.0f;
        float delayTime = 0.35f;
        float delayFeedback = 0.35f;
        float delayMix = 0.0f;
        float reverbSize = 0.5f;
        float reverbDamping = 0.5f;
        float reverbWidth = 1.0f;
        float reverbMix = 0.0f;
        float compThreshold = -18.0f; // dB
        float compRatio = 4.0f;
        float compAttack = 0.010f;   // seconds
        float compRelease = 0.100f;  // seconds
        float compMakeup = 0.0f;     // dB
        float compMix = 0.0f;
        float outputGain = 1.0f;
    };

    void prepareEffects (double sampleRate);
    void processDriveAndFilter (juce::AudioBuffer<float>& buffer, const ModulatedParams& mod);
    void processToneEq (juce::AudioBuffer<float>& buffer, const ModulatedParams& mod);
    void processPhaser (juce::AudioBuffer<float>& buffer, const ModulatedParams& mod);
    void processChorus (juce::AudioBuffer<float>& buffer, const ModulatedParams& mod);
    void processRotary (juce::AudioBuffer<float>& buffer, const ModulatedParams& mod);
    void processDelay (juce::AudioBuffer<float>& buffer, const ModulatedParams& mod);
    void processReverb (juce::AudioBuffer<float>& buffer, const ModulatedParams& mod);
    void processCompressor (juce::AudioBuffer<float>& buffer, const ModulatedParams& mod);
    void updatePeakMeter (const juce::AudioBuffer<float>& buffer, std::atomic<float>& peakStore);

    ModulatedParams buildBaseParams() const;
    /** Apply one LFO's modulation on top of existing params (chain LFO1 then LFO2). */
    ModulatedParams applyLfoModulation (const ModulatedParams& base, float lfoValue,
                                        float depth, int targetIdx, bool bipolar) const;
    /** index 0 = LFO1, 1 = LFO2 */
    float advanceAndSampleLfo (int lfoIndex, int numSamples);
    float getLfoRateHz (int lfoIndex) const;
    float getHostBpm() const;
    float getDelayTimeSeconds() const;
    static float syncDivisionToBeats (int divisionIndex);
    static float lfoWaveSample (double phase, LfoWaveform wave, float& holdValue, bool& holdInit);
    static float allpass (float x, float a, float& z) noexcept;
    static float phaserCoefficient (float cutoffHz, double sampleRate) noexcept;
    static void speedToHornDrumHz (float speed01, float& hornHz, float& drumHz) noexcept;
    int getPhaserStageCount() const;
    float smoothToward (float current, float target, float timeSeconds) const noexcept;
    void applySmoothedGain (juce::AudioBuffer<float>& buffer, float targetGain, float& smoothState) noexcept;

    juce::AudioProcessorValueTreeState apvts;
    PresetManager presetManager;

    // Drive / filter (per-channel IIR from juce_audio_basics)
    juce::IIRFilter filterL, filterR;
    int lastFilterType = -1;
    float lastCutoff = -1.0f;
    float lastResonance = -1.0f;
    float smoothCutoff = 8000.0f;
    float smoothResonance = 0.707f;
    float smoothDrive = 0.0f;

    // 3-band tone stack (low shelf / mid peak / high shelf), stereo
    juce::IIRFilter eqBassL, eqBassR;
    juce::IIRFilter eqMidL, eqMidR;
    juce::IIRFilter eqTrebleL, eqTrebleR;
    float lastEqBass = 1.0e9f;
    float lastEqMid = 1.0e9f;
    float lastEqTreble = 1.0e9f;
    float lastEqMidFreq = -1.0f;
    float smoothEqBass = 0.0f;
    float smoothEqMid = 0.0f;
    float smoothEqTreble = 0.0f;
    float smoothEqMidFreq = 1000.0f;

    // Phaser (stereo multi-stage first-order allpass)
    float phaserZ[2][maxPhaserStages] {};
    float phaserFeedbackSample[2] { 0.0f, 0.0f };
    double phaserLfoPhase = 0.0;

    // Rotary / Leslie (horn + drum, Doppler delay + AM + pan)
    juce::IIRFilter rotaryCrossoverL, rotaryCrossoverR; // low-pass for drum
    juce::AudioBuffer<float> rotaryDelayBuffer;         // mono delay line for Doppler
    int rotaryDelayWritePos = 0;
    float rotaryCurrentSpeed = 0.0f; // ramped 0..1
    double hornPhase = 0.0;
    double drumPhase = 0.0;

    // Delay (stereo circular buffer + smoothed time / mix)
    juce::AudioBuffer<float> delayBuffer;
    int delayWritePos = 0;
    float smoothDelayTime = 0.35f;
    float smoothDelayFeedback = 0.35f;
    float smoothDelayMix = 0.0f;

    // Chorus (stereo modulated delay)
    juce::AudioBuffer<float> chorusBuffer;
    int chorusWritePos = 0;
    double chorusLfoPhase = 0.0;

    // Dual modulation LFOs
    static constexpr int numLfos = 2;
    double lfoPhase[numLfos] { 0.0, 0.0 };
    float lfoHoldValue[numLfos] { 0.0f, 0.0f };
    bool lfoHoldInitialised[numLfos] { false, false };
    std::atomic<float> lfoDisplayValue { 0.0f };
    std::atomic<float> lfo2DisplayValue { 0.0f };

    // Reverb
    juce::Reverb reverb;

    // Compressor / limiter (stereo-linked peak, soft knee)
    float compEnvelope = 0.0f;
    float compGainSmooth = 1.0f;
    std::atomic<float> compGrDb { 0.0f };

    // Meters (linear peak, GUI converts to dB)
    std::atomic<float> inputPeakLinear  { 0.0f };
    std::atomic<float> outputPeakLinear { 0.0f };

    // Dezippering for block-rate / LFO-driven parameters
    float smoothInputGain = 1.0f;
    float smoothOutputGain = 1.0f;
    float smoothPhaserMix = 0.0f;
    float smoothChorusMix = 0.0f;
    float smoothRotaryMix = 0.0f;
    float smoothReverbMix = 0.0f;
    float smoothCompMix = 0.0f;

    double currentSampleRate = 44100.0;
    static constexpr float maxDelaySeconds = 2.0f;
    static constexpr float maxChorusDelaySeconds = 0.05f;
    static constexpr float maxRotaryDelaySeconds = 0.012f; // ~12 ms Doppler

    //==============================================================================
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (APatheticFXAudioProcessor)
};
