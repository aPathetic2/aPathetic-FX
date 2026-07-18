#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
APatheticFXAudioProcessor::APatheticFXAudioProcessor()
    : AudioProcessor (BusesProperties()
                         .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                         .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "Parameters", createParameterLayout()),
      presetManager (apvts)
{
}

APatheticFXAudioProcessor::~APatheticFXAudioProcessor() = default;

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout APatheticFXAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    // ---- Input / Output ----
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "inputGain", 1 }, "Input Gain",
        juce::NormalisableRange<float> { 0.0f, 2.0f, 0.01f }, 1.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "outputGain", 1 }, "Output Gain",
        juce::NormalisableRange<float> { 0.0f, 2.0f, 0.01f }, 1.0f));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "bypass", 1 }, "Bypass", false));

    // ---- Drive / Filter ----
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "drive", 1 }, "Drive",
        juce::NormalisableRange<float> { 0.0f, 1.0f, 0.01f }, 0.0f));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "filterType", 1 }, "Filter Type",
        juce::StringArray { "Off", "Low Pass", "High Pass", "Band Pass" }, 0));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "filterCutoff", 1 }, "Cutoff",
        juce::NormalisableRange<float> { 20.0f, 20000.0f, 0.1f, 0.3f }, 8000.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "filterResonance", 1 }, "Resonance",
        juce::NormalisableRange<float> { 0.1f, 10.0f, 0.01f, 0.5f }, 0.707f));

    // ---- Tone EQ (3-band stack) ----
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "eqBass", 1 }, "EQ Bass",
        juce::NormalisableRange<float> { -12.0f, 12.0f, 0.1f }, 0.0f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction (
            [] (float v, int) { return juce::String (v, 1) + " dB"; })));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "eqMid", 1 }, "EQ Mid",
        juce::NormalisableRange<float> { -12.0f, 12.0f, 0.1f }, 0.0f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction (
            [] (float v, int) { return juce::String (v, 1) + " dB"; })));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "eqTreble", 1 }, "EQ Treble",
        juce::NormalisableRange<float> { -12.0f, 12.0f, 0.1f }, 0.0f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction (
            [] (float v, int) { return juce::String (v, 1) + " dB"; })));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "eqMidFreq", 1 }, "EQ Mid Freq",
        juce::NormalisableRange<float> { 200.0f, 5000.0f, 1.0f, 0.4f }, 1000.0f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction (
            [] (float v, int) { return juce::String (juce::roundToInt (v)) + " Hz"; })));

    // ---- LFO (modulation bus — more targets / shapes than the synth) ----
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "lfoRate", 1 }, "LFO Rate",
        juce::NormalisableRange<float> { 0.05f, 20.0f, 0.01f, 0.4f }, 1.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "lfoDepth", 1 }, "LFO Depth",
        juce::NormalisableRange<float> { 0.0f, 1.0f, 0.01f }, 0.0f));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "lfoWaveform", 1 }, "LFO Waveform",
        juce::StringArray { "Sine", "Saw", "Square", "Triangle", "S&H" }, 0));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "lfoTarget", 1 }, "LFO Target",
        juce::StringArray {
            "Off",
            "Cutoff",
            "Resonance",
            "Drive",
            "Chorus Depth",
            "Chorus Mix",
            "Delay Time",
            "Delay Fdbk",
            "Delay Mix",
            "Reverb Size",
            "Reverb Mix",
            "Output",
            "Phaser Rate",
            "Phaser Depth",
            "Phaser Mix",
            "Rotary Speed",
            "Rotary Depth",
            "Rotary Mix",
            "EQ Bass",
            "EQ Mid",
            "EQ Treble",
            "Comp Thresh",
            "Comp Ratio",
            "Comp Makeup"
        }, 0));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "lfoSync", 1 }, "LFO Sync", false));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "lfoDivision", 1 }, "LFO Division",
        juce::StringArray { "1/1", "1/2", "1/4", "1/4.", "1/8", "1/8.", "1/8T", "1/16", "1/16.", "1/32" },
        2)); // 1/4 default

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "lfoPhase", 1 }, "LFO Phase",
        juce::NormalisableRange<float> { 0.0f, 360.0f, 1.0f }, 0.0f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction (
            [] (float v, int) { return juce::String (juce::roundToInt (v)) + "°"; })));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "lfoBipolar", 1 }, "LFO Bipolar", true));

    // ---- LFO 2 (independent second modulation bus) ----
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "lfo2Rate", 1 }, "LFO 2 Rate",
        juce::NormalisableRange<float> { 0.05f, 20.0f, 0.01f, 0.4f }, 0.5f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "lfo2Depth", 1 }, "LFO 2 Depth",
        juce::NormalisableRange<float> { 0.0f, 1.0f, 0.01f }, 0.0f));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "lfo2Waveform", 1 }, "LFO 2 Waveform",
        juce::StringArray { "Sine", "Saw", "Square", "Triangle", "S&H" }, 0));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "lfo2Target", 1 }, "LFO 2 Target",
        juce::StringArray {
            "Off",
            "Cutoff",
            "Resonance",
            "Drive",
            "Chorus Depth",
            "Chorus Mix",
            "Delay Time",
            "Delay Fdbk",
            "Delay Mix",
            "Reverb Size",
            "Reverb Mix",
            "Output",
            "Phaser Rate",
            "Phaser Depth",
            "Phaser Mix",
            "Rotary Speed",
            "Rotary Depth",
            "Rotary Mix",
            "EQ Bass",
            "EQ Mid",
            "EQ Treble",
            "Comp Thresh",
            "Comp Ratio",
            "Comp Makeup"
        }, 0));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "lfo2Sync", 1 }, "LFO 2 Sync", false));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "lfo2Division", 1 }, "LFO 2 Division",
        juce::StringArray { "1/1", "1/2", "1/4", "1/4.", "1/8", "1/8.", "1/8T", "1/16", "1/16.", "1/32" },
        4)); // 1/8 default (offset from LFO1's 1/4)

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "lfo2Phase", 1 }, "LFO 2 Phase",
        juce::NormalisableRange<float> { 0.0f, 360.0f, 1.0f }, 90.0f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction (
            [] (float v, int) { return juce::String (juce::roundToInt (v)) + "°"; })));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "lfo2Bipolar", 1 }, "LFO 2 Bipolar", true));

    // ---- Phaser ----
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "phaserRate", 1 }, "Phaser Rate",
        juce::NormalisableRange<float> { 0.05f, 5.0f, 0.01f, 0.4f }, 0.4f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "phaserDepth", 1 }, "Phaser Depth",
        juce::NormalisableRange<float> { 0.0f, 1.0f, 0.01f }, 0.7f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "phaserFeedback", 1 }, "Phaser Feedback",
        juce::NormalisableRange<float> { 0.0f, 0.95f, 0.01f }, 0.4f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "phaserMix", 1 }, "Phaser Mix",
        juce::NormalisableRange<float> { 0.0f, 1.0f, 0.01f }, 0.0f));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "phaserStages", 1 }, "Phaser Stages",
        juce::StringArray { "4", "6", "8", "12" }, 1)); // 6 stages default

    // ---- Chorus ----
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "chorusRate", 1 }, "Chorus Rate",
        juce::NormalisableRange<float> { 0.05f, 5.0f, 0.01f, 0.4f }, 0.5f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "chorusDepth", 1 }, "Chorus Depth",
        juce::NormalisableRange<float> { 0.0f, 1.0f, 0.01f }, 0.4f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "chorusMix", 1 }, "Chorus Mix",
        juce::NormalisableRange<float> { 0.0f, 1.0f, 0.01f }, 0.0f));

    // ---- Rotary / Leslie ----
    // Speed: 0 = stop, ~0.5 = chorale (slow), 1 = tremolo (fast)
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "rotarySpeed", 1 }, "Rotary Speed",
        juce::NormalisableRange<float> { 0.0f, 1.0f, 0.01f }, 0.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "rotaryAccel", 1 }, "Rotary Accel",
        juce::NormalisableRange<float> { 0.05f, 1.0f, 0.01f }, 0.4f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "rotaryDepth", 1 }, "Rotary Depth",
        juce::NormalisableRange<float> { 0.0f, 1.0f, 0.01f }, 0.65f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "rotaryBalance", 1 }, "Rotary Balance",
        juce::NormalisableRange<float> { 0.0f, 1.0f, 0.01f }, 0.55f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "rotaryMix", 1 }, "Rotary Mix",
        juce::NormalisableRange<float> { 0.0f, 1.0f, 0.01f }, 0.0f));

    // ---- Delay ----
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "delayTime", 1 }, "Delay Time",
        juce::NormalisableRange<float> { 0.01f, 2.0f, 0.001f, 0.4f }, 0.35f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "delayFeedback", 1 }, "Delay Feedback",
        juce::NormalisableRange<float> { 0.0f, 0.95f, 0.01f }, 0.35f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "delayMix", 1 }, "Delay Mix",
        juce::NormalisableRange<float> { 0.0f, 1.0f, 0.01f }, 0.0f));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "delaySync", 1 }, "Delay Sync", false));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "delayDivision", 1 }, "Delay Division",
        juce::StringArray { "1/1", "1/2", "1/4", "1/4.", "1/8", "1/8.", "1/8T", "1/16", "1/16.", "1/32" },
        4)); // 1/8 default

    // ---- Reverb ----
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "reverbSize", 1 }, "Reverb Size",
        juce::NormalisableRange<float> { 0.0f, 1.0f, 0.01f }, 0.5f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "reverbDamping", 1 }, "Reverb Damping",
        juce::NormalisableRange<float> { 0.0f, 1.0f, 0.01f }, 0.5f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "reverbWidth", 1 }, "Reverb Width",
        juce::NormalisableRange<float> { 0.0f, 1.0f, 0.01f }, 1.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "reverbMix", 1 }, "Reverb Mix",
        juce::NormalisableRange<float> { 0.0f, 1.0f, 0.01f }, 0.0f));

    // ---- Compressor / limiter (end of chain, before output gain) ----
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "compThreshold", 1 }, "Comp Threshold",
        juce::NormalisableRange<float> { -60.0f, 0.0f, 0.1f }, -18.0f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction (
            [] (float v, int) { return juce::String (v, 1) + " dB"; })));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "compRatio", 1 }, "Comp Ratio",
        juce::NormalisableRange<float> { 1.0f, 20.0f, 0.1f, 0.5f }, 4.0f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction (
            [] (float v, int)
            {
                if (v >= 19.5f)
                    return juce::String ("Limit");
                return juce::String (v, 1) + ":1";
            })));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "compAttack", 1 }, "Comp Attack",
        juce::NormalisableRange<float> { 0.0005f, 0.1f, 0.0001f, 0.4f }, 0.010f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction (
            [] (float v, int) { return juce::String (v * 1000.0f, 1) + " ms"; })));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "compRelease", 1 }, "Comp Release",
        juce::NormalisableRange<float> { 0.01f, 1.0f, 0.001f, 0.4f }, 0.100f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction (
            [] (float v, int) { return juce::String (v * 1000.0f, 0) + " ms"; })));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "compMakeup", 1 }, "Comp Makeup",
        juce::NormalisableRange<float> { 0.0f, 24.0f, 0.1f }, 0.0f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction (
            [] (float v, int) { return juce::String (v, 1) + " dB"; })));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "compMix", 1 }, "Comp Mix",
        juce::NormalisableRange<float> { 0.0f, 1.0f, 0.01f }, 0.0f));

    return { params.begin(), params.end() };
}

//==============================================================================
const juce::String APatheticFXAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool APatheticFXAudioProcessor::acceptsMidi() const
{
    return false;
}

bool APatheticFXAudioProcessor::producesMidi() const
{
    return false;
}

bool APatheticFXAudioProcessor::isMidiEffect() const
{
    return false;
}

double APatheticFXAudioProcessor::getTailLengthSeconds() const
{
    return 12.0;
}

int APatheticFXAudioProcessor::getNumPrograms()
{
    return 1;
}

int APatheticFXAudioProcessor::getCurrentProgram()
{
    return 0;
}

void APatheticFXAudioProcessor::setCurrentProgram (int /*index*/) {}

const juce::String APatheticFXAudioProcessor::getProgramName (int /*index*/)
{
    return {};
}

void APatheticFXAudioProcessor::changeProgramName (int /*index*/, const juce::String& /*newName*/) {}

//==============================================================================
void APatheticFXAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    prepareEffects (sampleRate);
    juce::ignoreUnused (samplesPerBlock);
}

void APatheticFXAudioProcessor::releaseResources()
{
    delayBuffer.setSize (0, 0);
    chorusBuffer.setSize (0, 0);
    rotaryDelayBuffer.setSize (0, 0);
}

void APatheticFXAudioProcessor::prepareEffects (double sampleRate)
{
    const int maxDelaySamples = juce::jmax (1, (int) std::ceil (sampleRate * (double) maxDelaySeconds) + 2);
    delayBuffer.setSize (2, maxDelaySamples);
    delayBuffer.clear();
    delayWritePos = 0;

    const int maxChorusSamples = juce::jmax (1, (int) std::ceil (sampleRate * (double) maxChorusDelaySeconds) + 8);
    chorusBuffer.setSize (2, maxChorusSamples);
    chorusBuffer.clear();
    chorusWritePos = 0;
    chorusLfoPhase = 0.0;

    for (int i = 0; i < numLfos; ++i)
    {
        lfoPhase[i] = 0.0;
        lfoHoldValue[i] = 0.0f;
        lfoHoldInitialised[i] = false;
    }
    lfoDisplayValue.store (0.0f, std::memory_order_relaxed);
    lfo2DisplayValue.store (0.0f, std::memory_order_relaxed);

    phaserLfoPhase = 0.0;
    phaserFeedbackSample[0] = 0.0f;
    phaserFeedbackSample[1] = 0.0f;
    for (int ch = 0; ch < 2; ++ch)
        for (int s = 0; s < maxPhaserStages; ++s)
            phaserZ[ch][s] = 0.0f;

    const int maxRotarySamples = juce::jmax (8, (int) std::ceil (sampleRate * (double) maxRotaryDelaySeconds) + 8);
    rotaryDelayBuffer.setSize (1, maxRotarySamples);
    rotaryDelayBuffer.clear();
    rotaryDelayWritePos = 0;
    rotaryCurrentSpeed = 0.0f;
    hornPhase = 0.0;
    drumPhase = 0.0;

    // ~800 Hz crossover for drum (lows) vs horn (highs)
    const auto xo = juce::IIRCoefficients::makeLowPass (sampleRate, 800.0);
    rotaryCrossoverL.setCoefficients (xo);
    rotaryCrossoverR.setCoefficients (xo);
    rotaryCrossoverL.reset();
    rotaryCrossoverR.reset();

    filterL.reset();
    filterR.reset();
    lastFilterType = -1;
    lastCutoff = -1.0f;
    lastResonance = -1.0f;
    smoothCutoff = 8000.0f;
    smoothResonance = 0.707f;
    smoothDrive = 0.0f;

    eqBassL.reset();
    eqBassR.reset();
    eqMidL.reset();
    eqMidR.reset();
    eqTrebleL.reset();
    eqTrebleR.reset();
    lastEqBass = 1.0e9f;
    lastEqMid = 1.0e9f;
    lastEqTreble = 1.0e9f;
    lastEqMidFreq = -1.0f;
    smoothEqBass = 0.0f;
    smoothEqMid = 0.0f;
    smoothEqTreble = 0.0f;
    smoothEqMidFreq = 1000.0f;

    smoothDelayTime = 0.35f;
    smoothDelayFeedback = 0.35f;
    smoothDelayMix = 0.0f;

    smoothInputGain = 1.0f;
    smoothOutputGain = 1.0f;
    smoothPhaserMix = 0.0f;
    smoothChorusMix = 0.0f;
    smoothRotaryMix = 0.0f;
    smoothReverbMix = 0.0f;
    smoothCompMix = 0.0f;

    compEnvelope = 0.0f;
    compGainSmooth = 1.0f;
    compGrDb.store (0.0f, std::memory_order_relaxed);

    reverb.setSampleRate (sampleRate);
    reverb.reset();
}

float APatheticFXAudioProcessor::smoothToward (float current, float target, float timeSeconds) const noexcept
{
    if (currentSampleRate <= 0.0)
        return target;

    // One-pole toward target over ~timeSeconds (block-rate friendly)
    const float coef = 1.0f - std::exp (-1.0f / (juce::jmax (0.001f, timeSeconds) * (float) currentSampleRate));
    // Scale for typical block: approximate multi-sample step for one block of ~128
    const float blockCoef = 1.0f - std::pow (1.0f - coef, 128.0f);
    return current + (target - current) * juce::jlimit (0.0f, 1.0f, blockCoef);
}

void APatheticFXAudioProcessor::applySmoothedGain (juce::AudioBuffer<float>& buffer,
                                                   float targetGain,
                                                   float& smoothState) noexcept
{
    const int numSamples = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();

    if (numSamples <= 0 || numChannels <= 0)
        return;

    const float coef = (currentSampleRate > 0.0)
                     ? (1.0f - std::exp (-1.0f / (0.015f * (float) currentSampleRate))) // ~15 ms
                     : 1.0f;

    for (int i = 0; i < numSamples; ++i)
    {
        smoothState += coef * (targetGain - smoothState);
        const float g = smoothState;

        for (int ch = 0; ch < numChannels; ++ch)
            buffer.getWritePointer (ch)[i] *= g;
    }
}

float APatheticFXAudioProcessor::allpass (float x, float a, float& z) noexcept
{
    const float y = -a * x + z;
    z = x + a * y;
    return y;
}

float APatheticFXAudioProcessor::phaserCoefficient (float cutoffHz, double sampleRate) noexcept
{
    const float fc = juce::jlimit (20.0f, (float) sampleRate * 0.45f, cutoffHz);
    const float t = std::tan (juce::MathConstants<float>::pi * fc / (float) sampleRate);
    return (1.0f - t) / (1.0f + t);
}

int APatheticFXAudioProcessor::getPhaserStageCount() const
{
    // Choice: 0=4, 1=6, 2=8, 3=12
    switch (juce::roundToInt (apvts.getRawParameterValue ("phaserStages")->load()))
    {
        case 0:  return 4;
        case 1:  return 6;
        case 2:  return 8;
        case 3:  return 12;
        default: return 6;
    }
}

void APatheticFXAudioProcessor::speedToHornDrumHz (float speed01, float& hornHz, float& drumHz) noexcept
{
    // Classic Leslie-ish: ~0.8/0.7 Hz chorale, ~6.7/5.5 Hz tremolo
    constexpr float slowHorn = 0.82f, fastHorn = 6.7f;
    constexpr float slowDrum = 0.70f, fastDrum = 5.5f;
    const float s = juce::jlimit (0.0f, 1.0f, speed01);

    if (s <= 0.5f)
    {
        const float t = s * 2.0f; // 0..1 up to chorale
        hornHz = slowHorn * t;
        drumHz = slowDrum * t;
    }
    else
    {
        const float t = (s - 0.5f) * 2.0f; // 0..1 chorale → tremolo
        hornHz = slowHorn + (fastHorn - slowHorn) * t;
        drumHz = slowDrum + (fastDrum - slowDrum) * t;
    }
}

float APatheticFXAudioProcessor::getHostBpm() const
{
    if (auto* head = getPlayHead())
    {
        if (auto position = head->getPosition())
        {
            if (auto bpm = position->getBpm())
                if (*bpm > 1.0 && *bpm < 400.0)
                    return (float) *bpm;
        }
    }

    return 120.0f;
}

float APatheticFXAudioProcessor::syncDivisionToBeats (int divisionIndex)
{
    switch (juce::jlimit (0, 9, divisionIndex))
    {
        case 0:  return 4.0f;          // 1/1
        case 1:  return 2.0f;          // 1/2
        case 2:  return 1.0f;          // 1/4
        case 3:  return 1.5f;          // 1/4 dotted
        case 4:  return 0.5f;          // 1/8
        case 5:  return 0.75f;         // 1/8 dotted
        case 6:  return 1.0f / 3.0f;   // 1/8 triplet
        case 7:  return 0.25f;         // 1/16
        case 8:  return 0.375f;        // 1/16 dotted
        case 9:  return 0.125f;        // 1/32
        default: return 0.5f;
    }
}

float APatheticFXAudioProcessor::getDelayTimeSeconds() const
{
    const bool sync = apvts.getRawParameterValue ("delaySync")->load() > 0.5f;

    if (! sync)
        return apvts.getRawParameterValue ("delayTime")->load();

    const int division = juce::roundToInt (apvts.getRawParameterValue ("delayDivision")->load());
    const float beats = syncDivisionToBeats (division);
    const float bpm = getHostBpm();
    const float seconds = beats * (60.0f / bpm);

    return juce::jlimit (0.01f, maxDelaySeconds, seconds);
}

float APatheticFXAudioProcessor::getLfoRateHz (int lfoIndex) const
{
    const bool is2 = (lfoIndex == 1);
    const bool sync = apvts.getRawParameterValue (is2 ? "lfo2Sync" : "lfoSync")->load() > 0.5f;

    if (! sync)
        return juce::jmax (0.05f, apvts.getRawParameterValue (is2 ? "lfo2Rate" : "lfoRate")->load());

    // One full LFO cycle per N beats → rate in Hz
    const int division = juce::roundToInt (
        apvts.getRawParameterValue (is2 ? "lfo2Division" : "lfoDivision")->load());
    const float beats = syncDivisionToBeats (division);
    const float bpm = getHostBpm();
    const float secondsPerCycle = juce::jmax (0.01f, beats * (60.0f / bpm));

    return 1.0f / secondsPerCycle;
}

float APatheticFXAudioProcessor::lfoWaveSample (double phase, LfoWaveform wave,
                                               float& holdValue, bool& holdInit)
{
    const double twoPi = juce::MathConstants<double>::twoPi;
    const double t = phase / twoPi; // 0..1

    switch (wave)
    {
        case LfoWaveform::Sine:
            return (float) std::sin (phase);

        case LfoWaveform::Saw:
            return (float) (2.0 * t - 1.0);

        case LfoWaveform::Square:
            return t < 0.5 ? 1.0f : -1.0f;

        case LfoWaveform::Triangle:
            return (float) (t < 0.5 ? (4.0 * t - 1.0) : (3.0 - 4.0 * t));

        case LfoWaveform::SampleHold:
        {
            // New random step each cycle (phase wrapped externally)
            if (! holdInit)
            {
                holdValue = juce::Random::getSystemRandom().nextFloat() * 2.0f - 1.0f;
                holdInit = true;
            }

            return holdValue;
        }

        default:
            return (float) std::sin (phase);
    }
}

float APatheticFXAudioProcessor::advanceAndSampleLfo (int lfoIndex, int numSamples)
{
    if (currentSampleRate <= 0.0)
        return 0.0f;

    const int idx = juce::jlimit (0, numLfos - 1, lfoIndex);
    const bool is2 = (idx == 1);

    const float rateHz = getLfoRateHz (idx);
    const float phaseOffsetDeg = apvts.getRawParameterValue (is2 ? "lfo2Phase" : "lfoPhase")->load();
    const int waveIdx = juce::roundToInt (
        apvts.getRawParameterValue (is2 ? "lfo2Waveform" : "lfoWaveform")->load());
    const auto wave = static_cast<LfoWaveform> (juce::jlimit (0, 4, waveIdx));
    const bool bipolar = apvts.getRawParameterValue (is2 ? "lfo2Bipolar" : "lfoBipolar")->load() > 0.5f;

    const double twoPi = juce::MathConstants<double>::twoPi;
    const double phaseInc = twoPi * (double) rateHz / currentSampleRate;
    const double phaseOffset = (double) phaseOffsetDeg * juce::MathConstants<double>::pi / 180.0;

    // Sample at mid-block for stable modulation of block-rate effect params
    const int mid = juce::jmax (0, numSamples / 2);
    double phaseAtMid = lfoPhase[idx] + phaseInc * (double) mid + phaseOffset;

    while (phaseAtMid >= twoPi) phaseAtMid -= twoPi;
    while (phaseAtMid < 0.0)    phaseAtMid += twoPi;

    // Detect cycle wraps for S&H while advancing
    for (int i = 0; i < numSamples; ++i)
    {
        lfoPhase[idx] += phaseInc;

        if (lfoPhase[idx] >= twoPi)
        {
            lfoPhase[idx] -= twoPi;

            if (wave == LfoWaveform::SampleHold)
            {
                lfoHoldValue[idx] = juce::Random::getSystemRandom().nextFloat() * 2.0f - 1.0f;
                lfoHoldInitialised[idx] = true;
            }
        }
    }

    float raw = lfoWaveSample (phaseAtMid, wave, lfoHoldValue[idx], lfoHoldInitialised[idx]);

    // Unipolar remaps bipolar -1..1 → 0..1 (then re-centre later as 0..+depth)
    if (! bipolar)
        raw = raw * 0.5f + 0.5f;

    if (idx == 0)
        lfoDisplayValue.store (raw, std::memory_order_relaxed);
    else
        lfo2DisplayValue.store (raw, std::memory_order_relaxed);

    return raw;
}

APatheticFXAudioProcessor::ModulatedParams APatheticFXAudioProcessor::buildBaseParams() const
{
    ModulatedParams p;
    p.drive           = apvts.getRawParameterValue ("drive")->load();
    p.filterCutoff    = apvts.getRawParameterValue ("filterCutoff")->load();
    p.filterResonance = apvts.getRawParameterValue ("filterResonance")->load();
    p.eqBass          = apvts.getRawParameterValue ("eqBass")->load();
    p.eqMid           = apvts.getRawParameterValue ("eqMid")->load();
    p.eqTreble        = apvts.getRawParameterValue ("eqTreble")->load();
    p.eqMidFreq       = apvts.getRawParameterValue ("eqMidFreq")->load();
    p.phaserRate      = apvts.getRawParameterValue ("phaserRate")->load();
    p.phaserDepth     = apvts.getRawParameterValue ("phaserDepth")->load();
    p.phaserFeedback  = apvts.getRawParameterValue ("phaserFeedback")->load();
    p.phaserMix       = apvts.getRawParameterValue ("phaserMix")->load();
    p.chorusRate      = apvts.getRawParameterValue ("chorusRate")->load();
    p.chorusDepth     = apvts.getRawParameterValue ("chorusDepth")->load();
    p.chorusMix       = apvts.getRawParameterValue ("chorusMix")->load();
    p.rotarySpeed     = apvts.getRawParameterValue ("rotarySpeed")->load();
    p.rotaryAccel     = apvts.getRawParameterValue ("rotaryAccel")->load();
    p.rotaryDepth     = apvts.getRawParameterValue ("rotaryDepth")->load();
    p.rotaryBalance   = apvts.getRawParameterValue ("rotaryBalance")->load();
    p.rotaryMix       = apvts.getRawParameterValue ("rotaryMix")->load();
    p.delayTime       = getDelayTimeSeconds();
    p.delayFeedback   = apvts.getRawParameterValue ("delayFeedback")->load();
    p.delayMix        = apvts.getRawParameterValue ("delayMix")->load();
    p.reverbSize      = apvts.getRawParameterValue ("reverbSize")->load();
    p.reverbDamping   = apvts.getRawParameterValue ("reverbDamping")->load();
    p.reverbWidth     = apvts.getRawParameterValue ("reverbWidth")->load();
    p.reverbMix       = apvts.getRawParameterValue ("reverbMix")->load();
    p.compThreshold   = apvts.getRawParameterValue ("compThreshold")->load();
    p.compRatio       = apvts.getRawParameterValue ("compRatio")->load();
    p.compAttack      = apvts.getRawParameterValue ("compAttack")->load();
    p.compRelease     = apvts.getRawParameterValue ("compRelease")->load();
    p.compMakeup      = apvts.getRawParameterValue ("compMakeup")->load();
    p.compMix         = apvts.getRawParameterValue ("compMix")->load();
    p.outputGain      = apvts.getRawParameterValue ("outputGain")->load();
    return p;
}

APatheticFXAudioProcessor::ModulatedParams
APatheticFXAudioProcessor::applyLfoModulation (const ModulatedParams& base, float lfoValue,
                                               float depth, int targetIdx, bool bipolar) const
{
    ModulatedParams m = base;

    const auto target = static_cast<LfoTarget> (juce::jlimit (0, 23, targetIdx));

    if (depth <= 0.0001f || target == LfoTarget::Off)
        return m;

    // Bipolar: lfoValue in -1..1. Unipolar: 0..1 (always adds positive amount).
    const float signedMod = bipolar ? lfoValue : (lfoValue * 2.0f - 1.0f);
    // For unipolar targets that should only open upward, use 0..1 path when not bipolar
    const float uni = bipolar ? (lfoValue * 0.5f + 0.5f) : lfoValue;

    switch (target)
    {
        case LfoTarget::FilterCutoff:
        {
            // Up to ±4 octaves around knob value
            constexpr float maxOctaves = 4.0f;
            const float octaves = signedMod * depth * maxOctaves;
            m.filterCutoff = juce::jlimit (20.0f, 20000.0f,
                                           base.filterCutoff * std::pow (2.0f, octaves));
            break;
        }

        case LfoTarget::FilterResonance:
        {
            const float span = (10.0f - 0.1f) * depth;
            m.filterResonance = juce::jlimit (0.1f, 10.0f,
                                              base.filterResonance + signedMod * span * 0.5f);
            break;
        }

        case LfoTarget::Drive:
            m.drive = juce::jlimit (0.0f, 1.0f, base.drive + signedMod * depth);
            break;

        case LfoTarget::ChorusDepth:
            m.chorusDepth = juce::jlimit (0.0f, 1.0f, base.chorusDepth + signedMod * depth);
            break;

        case LfoTarget::ChorusMix:
            m.chorusMix = juce::jlimit (0.0f, 1.0f, base.chorusMix + signedMod * depth);
            break;

        case LfoTarget::DelayTime:
        {
            // Multiplicative time sway (±1 octave worth of time when depth=1)
            const float ratio = std::pow (2.0f, signedMod * depth);
            m.delayTime = juce::jlimit (0.01f, maxDelaySeconds, base.delayTime * ratio);
            break;
        }

        case LfoTarget::DelayFeedback:
            m.delayFeedback = juce::jlimit (0.0f, 0.95f, base.delayFeedback + signedMod * depth * 0.5f);
            break;

        case LfoTarget::DelayMix:
            m.delayMix = juce::jlimit (0.0f, 1.0f, base.delayMix + signedMod * depth);
            break;

        case LfoTarget::ReverbSize:
            m.reverbSize = juce::jlimit (0.0f, 1.0f, base.reverbSize + signedMod * depth);
            break;

        case LfoTarget::ReverbMix:
            m.reverbMix = juce::jlimit (0.0f, 1.0f, base.reverbMix + signedMod * depth);
            break;

        case LfoTarget::OutputGain:
        {
            // Tremolo-style: depth=1 can duck to silence (unipolar prefer) or ± gain
            if (bipolar)
                m.outputGain = juce::jlimit (0.0f, 2.0f, base.outputGain * (1.0f + signedMod * depth));
            else
                m.outputGain = juce::jlimit (0.0f, 2.0f, base.outputGain * (1.0f - depth + uni * depth));
            break;
        }

        case LfoTarget::PhaserRate:
            m.phaserRate = juce::jlimit (0.05f, 5.0f, base.phaserRate * std::pow (2.0f, signedMod * depth));
            break;

        case LfoTarget::PhaserDepth:
            m.phaserDepth = juce::jlimit (0.0f, 1.0f, base.phaserDepth + signedMod * depth);
            break;

        case LfoTarget::PhaserMix:
            m.phaserMix = juce::jlimit (0.0f, 1.0f, base.phaserMix + signedMod * depth);
            break;

        case LfoTarget::RotarySpeed:
            m.rotarySpeed = juce::jlimit (0.0f, 1.0f, base.rotarySpeed + signedMod * depth);
            break;

        case LfoTarget::RotaryDepth:
            m.rotaryDepth = juce::jlimit (0.0f, 1.0f, base.rotaryDepth + signedMod * depth);
            break;

        case LfoTarget::RotaryMix:
            m.rotaryMix = juce::jlimit (0.0f, 1.0f, base.rotaryMix + signedMod * depth);
            break;

        case LfoTarget::EqBass:
            m.eqBass = juce::jlimit (-12.0f, 12.0f, base.eqBass + signedMod * depth * 12.0f);
            break;

        case LfoTarget::EqMid:
            m.eqMid = juce::jlimit (-12.0f, 12.0f, base.eqMid + signedMod * depth * 12.0f);
            break;

        case LfoTarget::EqTreble:
            m.eqTreble = juce::jlimit (-12.0f, 12.0f, base.eqTreble + signedMod * depth * 12.0f);
            break;

        case LfoTarget::CompThreshold:
            m.compThreshold = juce::jlimit (-60.0f, 0.0f, base.compThreshold + signedMod * depth * 24.0f);
            break;

        case LfoTarget::CompRatio:
            m.compRatio = juce::jlimit (1.0f, 20.0f, base.compRatio * std::pow (2.0f, signedMod * depth));
            break;

        case LfoTarget::CompMakeup:
            m.compMakeup = juce::jlimit (0.0f, 24.0f, base.compMakeup + signedMod * depth * 12.0f);
            break;

        case LfoTarget::Off:
        default:
            break;
    }

    return m;
}

bool APatheticFXAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto mainIn  = layouts.getMainInputChannelSet();
    const auto mainOut = layouts.getMainOutputChannelSet();

    if (mainOut != juce::AudioChannelSet::mono()
     && mainOut != juce::AudioChannelSet::stereo())
        return false;

    if (mainIn != mainOut)
        return false;

    return true;
}

//==============================================================================
void APatheticFXAudioProcessor::processDriveAndFilter (juce::AudioBuffer<float>& buffer,
                                                       const ModulatedParams& mod)
{
    // Smooth drive / filter targets (stops zipper noise when LFO or knobs move quickly)
    smoothDrive = smoothToward (smoothDrive, mod.drive, 0.02f);
    smoothCutoff = smoothToward (smoothCutoff, mod.filterCutoff, 0.025f);
    smoothResonance = smoothToward (smoothResonance, mod.filterResonance, 0.03f);

    const float drive = smoothDrive;
    const int filterTypeIdx = juce::roundToInt (apvts.getRawParameterValue ("filterType")->load());
    const float cutoff = smoothCutoff;
    const float resonance = smoothResonance;

    const int numChannels = buffer.getNumChannels();
    const int numSamples = buffer.getNumSamples();

    if (drive > 0.0001f)
    {
        const float preGain = 1.0f + drive * 12.0f;
        const float wetMix = drive;

        for (int ch = 0; ch < numChannels; ++ch)
        {
            auto* data = buffer.getWritePointer (ch);

            for (int i = 0; i < numSamples; ++i)
            {
                const float dry = data[i];
                const float wet = std::tanh (dry * preGain);
                data[i] = dry * (1.0f - wetMix) + wet * wetMix;
            }
        }
    }

    if (filterTypeIdx <= 0 || currentSampleRate <= 0.0)
        return;

    // Only rebuild coeffs when the smoothed values moved enough (avoids per-block thrash)
    if (filterTypeIdx != lastFilterType
        || std::abs (cutoff - lastCutoff) > 0.5f
        || std::abs (resonance - lastResonance) > 0.002f)
    {
        const float Q = juce::jmax (0.1f, resonance);
        const float safeFc = juce::jlimit (20.0f, (float) currentSampleRate * 0.45f, cutoff);
        juce::IIRCoefficients coeffs;

        switch (filterTypeIdx)
        {
            case 1:
                coeffs = juce::IIRCoefficients::makeLowPass (currentSampleRate, (double) safeFc, (double) Q);
                break;
            case 2:
                coeffs = juce::IIRCoefficients::makeHighPass (currentSampleRate, (double) safeFc, (double) Q);
                break;
            case 3:
                coeffs = juce::IIRCoefficients::makeBandPass (currentSampleRate, (double) safeFc, (double) Q);
                break;
            default:
                return;
        }

        filterL.setCoefficients (coeffs);
        filterR.setCoefficients (coeffs);
        lastFilterType = filterTypeIdx;
        lastCutoff = cutoff;
        lastResonance = resonance;
    }

    if (numChannels >= 1)
        filterL.processSamples (buffer.getWritePointer (0), numSamples);
    if (numChannels >= 2)
        filterR.processSamples (buffer.getWritePointer (1), numSamples);
}

void APatheticFXAudioProcessor::processToneEq (juce::AudioBuffer<float>& buffer,
                                               const ModulatedParams& mod)
{
    if (currentSampleRate <= 0.0)
        return;

    smoothEqBass = smoothToward (smoothEqBass, juce::jlimit (-12.0f, 12.0f, mod.eqBass), 0.03f);
    smoothEqMid = smoothToward (smoothEqMid, juce::jlimit (-12.0f, 12.0f, mod.eqMid), 0.03f);
    smoothEqTreble = smoothToward (smoothEqTreble, juce::jlimit (-12.0f, 12.0f, mod.eqTreble), 0.03f);
    smoothEqMidFreq = smoothToward (smoothEqMidFreq, juce::jlimit (200.0f, 5000.0f, mod.eqMidFreq), 0.04f);

    const float bassDb = smoothEqBass;
    const float midDb = smoothEqMid;
    const float trebleDb = smoothEqTreble;
    const float midFreq = smoothEqMidFreq;

    // Skip processing when flat (saves CPU; still keep filters warm if recently used)
    const bool flat = std::abs (bassDb) < 0.05f
                   && std::abs (midDb) < 0.05f
                   && std::abs (trebleDb) < 0.05f;

    if (flat)
        return;

    if (std::abs (bassDb - lastEqBass) > 0.05f
        || std::abs (midDb - lastEqMid) > 0.05f
        || std::abs (trebleDb - lastEqTreble) > 0.05f
        || std::abs (midFreq - lastEqMidFreq) > 2.0f)
    {
        constexpr float shelfQ = 0.707f;
        constexpr float midQ = 0.9f;
        constexpr float bassFreq = 200.0f;
        constexpr float trebleFreq = 4000.0f;

        const auto bassCoeffs = juce::IIRCoefficients::makeLowShelf (
            currentSampleRate, bassFreq, shelfQ, juce::Decibels::decibelsToGain (bassDb));
        const auto midCoeffs = juce::IIRCoefficients::makePeakFilter (
            currentSampleRate, (double) midFreq, midQ, juce::Decibels::decibelsToGain (midDb));
        const auto trebleCoeffs = juce::IIRCoefficients::makeHighShelf (
            currentSampleRate, trebleFreq, shelfQ, juce::Decibels::decibelsToGain (trebleDb));

        eqBassL.setCoefficients (bassCoeffs);
        eqBassR.setCoefficients (bassCoeffs);
        eqMidL.setCoefficients (midCoeffs);
        eqMidR.setCoefficients (midCoeffs);
        eqTrebleL.setCoefficients (trebleCoeffs);
        eqTrebleR.setCoefficients (trebleCoeffs);

        lastEqBass = bassDb;
        lastEqMid = midDb;
        lastEqTreble = trebleDb;
        lastEqMidFreq = midFreq;
    }

    const int numSamples = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();

    if (numChannels >= 1)
    {
        auto* l = buffer.getWritePointer (0);
        eqBassL.processSamples (l, numSamples);
        eqMidL.processSamples (l, numSamples);
        eqTrebleL.processSamples (l, numSamples);
    }

    if (numChannels >= 2)
    {
        auto* r = buffer.getWritePointer (1);
        eqBassR.processSamples (r, numSamples);
        eqMidR.processSamples (r, numSamples);
        eqTrebleR.processSamples (r, numSamples);
    }
}

void APatheticFXAudioProcessor::processPhaser (juce::AudioBuffer<float>& buffer,
                                               const ModulatedParams& mod)
{
    smoothPhaserMix = smoothToward (smoothPhaserMix, mod.phaserMix, 0.02f);
    const float mix = smoothPhaserMix;

    if (mix <= 0.0001f || currentSampleRate <= 0.0)
        return;

    const float rate = juce::jmax (0.05f, mod.phaserRate);
    const float depth = juce::jlimit (0.0f, 1.0f, mod.phaserDepth);
    const float feedback = juce::jlimit (0.0f, 0.95f, mod.phaserFeedback);
    const int stages = juce::jlimit (1, maxPhaserStages, getPhaserStageCount());

    const int numSamples = buffer.getNumSamples();
    const int numChannels = juce::jmin (2, buffer.getNumChannels());
    const double twoPi = juce::MathConstants<double>::twoPi;
    const double phaseInc = twoPi * (double) rate / currentSampleRate;

    // Sweep range (Hz): depth scales how far the notches travel
    constexpr float minHz = 120.0f;
    constexpr float maxHz = 2800.0f;
    const float centre = std::sqrt (minHz * maxHz);
    const float maxOctaves = 0.35f + depth * 2.4f; // deeper = wider sweep

    for (int i = 0; i < numSamples; ++i)
    {
        // Slight stereo offset on the internal LFO for width
        const float lfoL = (float) std::sin (phaserLfoPhase);
        const float lfoR = (float) std::sin (phaserLfoPhase + 0.35);

        for (int ch = 0; ch < numChannels; ++ch)
        {
            auto* data = buffer.getWritePointer (ch);
            const float dry = data[i];
            const float lfo = (ch == 0) ? lfoL : lfoR;

            const float fc = juce::jlimit (minHz, maxHz,
                                           centre * std::pow (2.0f, lfo * maxOctaves));
            const float a = phaserCoefficient (fc, currentSampleRate);

            float x = dry + phaserFeedbackSample[ch] * feedback;

            for (int s = 0; s < stages; ++s)
                x = allpass (x, a, phaserZ[ch][s]);

            phaserFeedbackSample[ch] = juce::jlimit (-1.5f, 1.5f, x);
            data[i] = dry * (1.0f - mix) + x * mix;
        }

        phaserLfoPhase += phaseInc;
        if (phaserLfoPhase >= twoPi)
            phaserLfoPhase -= twoPi;
    }
}

void APatheticFXAudioProcessor::processChorus (juce::AudioBuffer<float>& buffer,
                                               const ModulatedParams& mod)
{
    smoothChorusMix = smoothToward (smoothChorusMix, mod.chorusMix, 0.02f);
    const float rate  = mod.chorusRate;
    const float depth = mod.chorusDepth;
    const float mix   = smoothChorusMix;

    if (mix <= 0.0001f || chorusBuffer.getNumSamples() == 0 || currentSampleRate <= 0.0)
        return;

    const int bufferSize = chorusBuffer.getNumSamples();
    const int numSamples = buffer.getNumSamples();
    const bool stereo = buffer.getNumChannels() >= 2;

    const float baseDelayMs = 8.0f;
    const float modMs = 0.5f + depth * 5.0f;
    const double twoPi = juce::MathConstants<double>::twoPi;
    const double phaseInc = twoPi * (double) rate / currentSampleRate;

    auto* cL = chorusBuffer.getWritePointer (0);
    auto* cR = chorusBuffer.getNumChannels() > 1 ? chorusBuffer.getWritePointer (1) : cL;
    auto* outL = buffer.getWritePointer (0);
    auto* outR = stereo ? buffer.getWritePointer (1) : nullptr;

    for (int i = 0; i < numSamples; ++i)
    {
        const float dryL = outL[i];
        const float dryR = stereo ? outR[i] : dryL;

        cL[chorusWritePos] = dryL;
        cR[chorusWritePos] = dryR;

        const float lfoL = (float) std::sin (chorusLfoPhase);
        const float lfoR = (float) std::sin (chorusLfoPhase + juce::MathConstants<double>::halfPi);

        const float delayMsL = baseDelayMs + lfoL * modMs;
        const float delayMsR = baseDelayMs + lfoR * modMs;

        auto readAt = [bufferSize] (const float* buf, int writePos, float delaySamples) -> float
        {
            float readPos = (float) writePos - delaySamples;
            while (readPos < 0.0f)
                readPos += (float) bufferSize;

            const int i0 = (int) readPos;
            const int i1 = (i0 + 1) % bufferSize;
            const float frac = readPos - (float) i0;
            return buf[i0] * (1.0f - frac) + buf[i1] * frac;
        };

        const float dSamplesL = juce::jlimit (1.0f, (float) bufferSize - 2,
                                              delayMsL * 0.001f * (float) currentSampleRate);
        const float dSamplesR = juce::jlimit (1.0f, (float) bufferSize - 2,
                                              delayMsR * 0.001f * (float) currentSampleRate);

        const float wetL = readAt (cL, chorusWritePos, dSamplesL);
        const float wetR = readAt (cR, chorusWritePos, dSamplesR);

        outL[i] = dryL * (1.0f - mix) + wetL * mix;
        if (stereo)
            outR[i] = dryR * (1.0f - mix) + wetR * mix;

        if (++chorusWritePos >= bufferSize)
            chorusWritePos = 0;

        chorusLfoPhase += phaseInc;
        if (chorusLfoPhase >= twoPi)
            chorusLfoPhase -= twoPi;
    }
}

void APatheticFXAudioProcessor::processRotary (juce::AudioBuffer<float>& buffer,
                                               const ModulatedParams& mod)
{
    smoothRotaryMix = smoothToward (smoothRotaryMix, mod.rotaryMix, 0.025f);
    const float mix = smoothRotaryMix;

    if (mix <= 0.0001f || currentSampleRate <= 0.0
        || rotaryDelayBuffer.getNumSamples() == 0)
        return;

    const float targetSpeed = juce::jlimit (0.0f, 1.0f, mod.rotarySpeed);
    const float accel = juce::jlimit (0.05f, 1.0f, mod.rotaryAccel);
    const float depth = juce::jlimit (0.0f, 1.0f, mod.rotaryDepth);
    const float balance = juce::jlimit (0.0f, 1.0f, mod.rotaryBalance); // 0=drum, 1=horn
    const float hornGain = 0.35f + balance * 0.9f;
    const float drumGain = 0.35f + (1.0f - balance) * 0.9f;

    // Ramp current speed toward target (accel controls time constant)
    // Higher accel → faster approach. ~0.5–8 s full range depending on knob.
    const float rampPerSample = (0.15f + accel * 4.5f) / (float) currentSampleRate;

    const int numSamples = buffer.getNumSamples();
    const bool stereo = buffer.getNumChannels() >= 2;
    auto* outL = buffer.getWritePointer (0);
    auto* outR = stereo ? buffer.getWritePointer (1) : nullptr;

    const int delaySize = rotaryDelayBuffer.getNumSamples();
    auto* delayLine = rotaryDelayBuffer.getWritePointer (0);

    const double twoPi = juce::MathConstants<double>::twoPi;
    const float baseDelayMs = 2.5f;
    const float hornModMs = 0.4f + depth * 3.2f;
    const float drumModMs = 0.6f + depth * 4.0f;
    const float amAmount = 0.15f + depth * 0.55f;

    auto readDelay = [delaySize] (const float* buf, int writePos, float delaySamples) -> float
    {
        float readPos = (float) writePos - delaySamples;
        while (readPos < 0.0f)
            readPos += (float) delaySize;

        const int i0 = ((int) readPos) % delaySize;
        const int i1 = (i0 + 1) % delaySize;
        const float frac = readPos - std::floor (readPos);
        return buf[i0] * (1.0f - frac) + buf[i1] * frac;
    };

    for (int i = 0; i < numSamples; ++i)
    {
        // Smooth speed ramp
        if (rotaryCurrentSpeed < targetSpeed)
            rotaryCurrentSpeed = juce::jmin (targetSpeed, rotaryCurrentSpeed + rampPerSample);
        else if (rotaryCurrentSpeed > targetSpeed)
            rotaryCurrentSpeed = juce::jmax (targetSpeed, rotaryCurrentSpeed - rampPerSample);

        float hornHz = 0.0f, drumHz = 0.0f;
        speedToHornDrumHz (rotaryCurrentSpeed, hornHz, drumHz);

        const float dryL = outL[i];
        const float dryR = stereo ? outR[i] : dryL;
        const float mono = 0.5f * (dryL + dryR);

        // Write mono into Doppler delay
        delayLine[rotaryDelayWritePos] = mono;

        // Crossover: drum = LPF, horn ≈ residual
        float drumL = dryL;
        float drumR = dryR;
        rotaryCrossoverL.processSamples (&drumL, 1);
        if (stereo)
            rotaryCrossoverR.processSamples (&drumR, 1);
        else
            drumR = drumL;

        const float hornL = dryL - drumL;
        const float hornR = dryR - drumR;

        const float hornSin = (float) std::sin (hornPhase);
        const float hornCos = (float) std::cos (hornPhase);
        const float drumSin = (float) std::sin (drumPhase);
        const float drumCos = (float) std::cos (drumPhase);

        // Doppler read
        const float hornDelaySamp = juce::jlimit (1.0f, (float) delaySize - 2,
            (baseDelayMs + hornSin * hornModMs) * 0.001f * (float) currentSampleRate);
        const float drumDelaySamp = juce::jlimit (1.0f, (float) delaySize - 2,
            (baseDelayMs + 1.2f + drumSin * drumModMs) * 0.001f * (float) currentSampleRate);

        const float hornDop = readDelay (delayLine, rotaryDelayWritePos, hornDelaySamp);
        const float drumDop = readDelay (delayLine, rotaryDelayWritePos, drumDelaySamp);

        // Amplitude + stereo pan (rotating mics)
        const float hornAm = 1.0f - amAmount + amAmount * (0.5f + 0.5f * hornSin);
        const float drumAm = 1.0f - amAmount * 0.85f + amAmount * 0.85f * (0.5f + 0.5f * drumSin);

        const float hornPanL = 0.5f + 0.5f * hornCos;
        const float hornPanR = 0.5f - 0.5f * hornCos;
        const float drumPanL = 0.5f + 0.45f * drumCos;
        const float drumPanR = 0.5f - 0.45f * drumCos;

        // Blend Doppler mono with split-band dry for body
        const float hornBodyL = 0.55f * hornL + 0.45f * hornDop;
        const float hornBodyR = 0.55f * hornR + 0.45f * hornDop;
        const float drumBodyL = 0.6f * drumL + 0.4f * drumDop;
        const float drumBodyR = 0.6f * drumR + 0.4f * drumDop;

        const float wetL = (hornBodyL * hornAm * hornPanL * hornGain)
                         + (drumBodyL * drumAm * drumPanL * drumGain);
        const float wetR = (hornBodyR * hornAm * hornPanR * hornGain)
                         + (drumBodyR * drumAm * drumPanR * drumGain);

        outL[i] = dryL * (1.0f - mix) + wetL * mix;
        if (stereo)
            outR[i] = dryR * (1.0f - mix) + wetR * mix;

        if (++rotaryDelayWritePos >= delaySize)
            rotaryDelayWritePos = 0;

        hornPhase += twoPi * (double) hornHz / currentSampleRate;
        drumPhase += twoPi * (double) drumHz / currentSampleRate;
        if (hornPhase >= twoPi) hornPhase -= twoPi;
        if (drumPhase >= twoPi) drumPhase -= twoPi;
    }
}

void APatheticFXAudioProcessor::processDelay (juce::AudioBuffer<float>& buffer,
                                              const ModulatedParams& mod)
{
    // Smooth time/feedback/mix so LFO or knob moves don't click
    const float coef = (currentSampleRate > 0.0)
                     ? (1.0f - std::exp (-1.0f / (0.04f * (float) currentSampleRate))) // ~40 ms
                     : 1.0f;

    const int bufferSize = delayBuffer.getNumSamples();
    if (bufferSize == 0 || currentSampleRate <= 0.0)
        return;

    const int numSamples = buffer.getNumSamples();
    const bool stereo = buffer.getNumChannels() >= 2;

    auto* delayL = delayBuffer.getWritePointer (0);
    auto* delayR = delayBuffer.getNumChannels() > 1 ? delayBuffer.getWritePointer (1) : delayL;
    auto* outL = buffer.getWritePointer (0);
    auto* outR = stereo ? buffer.getWritePointer (1) : nullptr;

    const float targetTime = juce::jlimit (0.01f, maxDelaySeconds, mod.delayTime);
    const float targetFdbk = juce::jlimit (0.0f, 0.95f, mod.delayFeedback);
    const float targetMix  = juce::jlimit (0.0f, 1.0f, mod.delayMix);

    auto readFrac = [bufferSize] (const float* buf, int writePos, float delaySamples) -> float
    {
        float readPos = (float) writePos - delaySamples;
        while (readPos < 0.0f)
            readPos += (float) bufferSize;

        const int i0 = ((int) readPos) % bufferSize;
        const int i1 = (i0 + 1) % bufferSize;
        const float frac = readPos - std::floor (readPos);
        return buf[i0] * (1.0f - frac) + buf[i1] * frac;
    };

    for (int i = 0; i < numSamples; ++i)
    {
        smoothDelayTime     += coef * (targetTime - smoothDelayTime);
        smoothDelayFeedback += coef * (targetFdbk - smoothDelayFeedback);
        smoothDelayMix      += coef * (targetMix  - smoothDelayMix);

        const float mix = smoothDelayMix;
        const float feedback = smoothDelayFeedback;

        // Still advance the line when mix is tiny so state stays coherent
        const float delaySamples = juce::jlimit (1.0f, (float) bufferSize - 2,
                                                 smoothDelayTime * (float) currentSampleRate);

        const float dryL = outL[i];
        const float dryR = stereo ? outR[i] : dryL;

        const float delayedL = readFrac (delayL, delayWritePos, delaySamples);
        const float delayedR = readFrac (delayR, delayWritePos, delaySamples);

        if (mix > 0.0001f)
        {
            outL[i] = dryL * (1.0f - mix) + delayedL * mix;
            if (stereo)
                outR[i] = dryR * (1.0f - mix) + delayedR * mix;
        }

        // Soft clip feedback path to avoid runaway clicks
        const float fbL = juce::jlimit (-1.2f, 1.2f, dryL + delayedL * feedback);
        const float fbR = juce::jlimit (-1.2f, 1.2f, dryR + delayedR * feedback);
        delayL[delayWritePos] = fbL;
        delayR[delayWritePos] = fbR;

        if (++delayWritePos >= bufferSize)
            delayWritePos = 0;
    }
}

void APatheticFXAudioProcessor::processReverb (juce::AudioBuffer<float>& buffer,
                                               const ModulatedParams& mod)
{
    smoothReverbMix = smoothToward (smoothReverbMix, mod.reverbMix, 0.03f);
    const float size    = mod.reverbSize;
    const float damping = mod.reverbDamping;
    const float width   = mod.reverbWidth;
    const float mix     = smoothReverbMix;

    if (mix <= 0.0001f)
        return;

    juce::Reverb::Parameters params;
    params.roomSize   = juce::jlimit (0.0f, 1.0f, size);
    params.damping    = juce::jlimit (0.0f, 1.0f, damping);
    params.width      = juce::jlimit (0.0f, 1.0f, width);
    params.wetLevel   = mix;
    params.dryLevel   = 1.0f - mix * 0.85f;
    params.freezeMode = 0.0f;
    reverb.setParameters (params);

    if (buffer.getNumChannels() >= 2)
        reverb.processStereo (buffer.getWritePointer (0),
                              buffer.getWritePointer (1),
                              buffer.getNumSamples());
    else if (buffer.getNumChannels() == 1)
        reverb.processMono (buffer.getWritePointer (0), buffer.getNumSamples());
}

void APatheticFXAudioProcessor::processCompressor (juce::AudioBuffer<float>& buffer,
                                                   const ModulatedParams& mod)
{
    smoothCompMix = smoothToward (smoothCompMix, mod.compMix, 0.02f);
    const float mix = smoothCompMix;

    if (mix <= 0.0001f || currentSampleRate <= 0.0)
    {
        compGrDb.store (0.0f, std::memory_order_relaxed);
        return;
    }

    const float thresholdDb = juce::jlimit (-60.0f, 0.0f, mod.compThreshold);
    float ratio = juce::jmax (1.0f, mod.compRatio);
    // Near top of range, behave as a brickwall-ish limiter
    if (ratio >= 19.5f)
        ratio = 100.0f;

    const float attackSec = juce::jmax (0.0002f, mod.compAttack);
    const float releaseSec = juce::jmax (0.005f, mod.compRelease);
    const float makeupLin = juce::Decibels::decibelsToGain (juce::jlimit (0.0f, 24.0f, mod.compMakeup));
    constexpr float kneeDb = 6.0f; // soft knee width

    const float attackCoef = 1.0f - std::exp (-1.0f / (attackSec * (float) currentSampleRate));
    const float releaseCoef = 1.0f - std::exp (-1.0f / (releaseSec * (float) currentSampleRate));

    const int numSamples = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();
    const bool stereo = numChannels >= 2;

    auto* l = buffer.getWritePointer (0);
    auto* r = stereo ? buffer.getWritePointer (1) : nullptr;

    float maxGrDb = 0.0f;

    for (int i = 0; i < numSamples; ++i)
    {
        const float dryL = l[i];
        const float dryR = stereo ? r[i] : dryL;

        // Stereo-linked peak detector
        const float peak = stereo ? juce::jmax (std::abs (dryL), std::abs (dryR))
                                  : std::abs (dryL);

        if (peak > compEnvelope)
            compEnvelope += attackCoef * (peak - compEnvelope);
        else
            compEnvelope += releaseCoef * (peak - compEnvelope);

        const float envDb = juce::Decibels::gainToDecibels (juce::jmax (compEnvelope, 1.0e-7f), -100.0f);

        // Soft-knee transfer curve
        float grDb = 0.0f;
        const float halfKnee = kneeDb * 0.5f;
        const float over = envDb - thresholdDb;

        if (over > halfKnee)
        {
            // Above knee: full ratio
            grDb = over * (1.0f - 1.0f / ratio);
        }
        else if (over > -halfKnee)
        {
            // In knee: quadratic blend
            const float x = over + halfKnee;
            const float kneeRange = kneeDb;
            grDb = (x * x) * (1.0f - 1.0f / ratio) / (2.0f * kneeRange);
        }

        const float targetGain = juce::Decibels::decibelsToGain (-grDb) * makeupLin;

        // Smooth gain to avoid zipper / clicks
        const float smoothCoef = (targetGain < compGainSmooth) ? attackCoef : releaseCoef;
        compGainSmooth += smoothCoef * (targetGain - compGainSmooth);

        const float wetL = dryL * compGainSmooth;
        const float wetR = dryR * compGainSmooth;

        l[i] = dryL * (1.0f - mix) + wetL * mix;
        if (stereo)
            r[i] = dryR * (1.0f - mix) + wetR * mix;

        maxGrDb = juce::jmax (maxGrDb, grDb);
    }

    // Ballistics for GR meter display
    const float prev = compGrDb.load (std::memory_order_relaxed);
    const float next = (maxGrDb > prev) ? maxGrDb : prev * 0.9f + maxGrDb * 0.1f;
    compGrDb.store (next, std::memory_order_relaxed);
}

void APatheticFXAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                              juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    juce::ignoreUnused (midiMessages);

    for (int i = getTotalNumInputChannels(); i < getTotalNumOutputChannels(); ++i)
        buffer.clear (i, 0, buffer.getNumSamples());

    updatePeakMeter (buffer, inputPeakLinear);

    const bool bypassed = apvts.getRawParameterValue ("bypass")->load() > 0.5f;

    if (! bypassed)
    {
        const int n = buffer.getNumSamples();
        const float lfo1 = advanceAndSampleLfo (0, n);
        const float lfo2 = advanceAndSampleLfo (1, n);

        auto mod = buildBaseParams();
        mod = applyLfoModulation (mod, lfo1,
                                  apvts.getRawParameterValue ("lfoDepth")->load(),
                                  juce::roundToInt (apvts.getRawParameterValue ("lfoTarget")->load()),
                                  apvts.getRawParameterValue ("lfoBipolar")->load() > 0.5f);
        mod = applyLfoModulation (mod, lfo2,
                                  apvts.getRawParameterValue ("lfo2Depth")->load(),
                                  juce::roundToInt (apvts.getRawParameterValue ("lfo2Target")->load()),
                                  apvts.getRawParameterValue ("lfo2Bipolar")->load() > 0.5f);

        // Dezippered gains (hard applyGain + LFO→Output was a common click source)
        applySmoothedGain (buffer, apvts.getRawParameterValue ("inputGain")->load(), smoothInputGain);

        // Chain: drive/filter → EQ → phaser → chorus → rotary → delay → reverb → comp → out
        processDriveAndFilter (buffer, mod);
        processToneEq (buffer, mod);
        processPhaser (buffer, mod);
        processChorus (buffer, mod);
        processRotary (buffer, mod);
        processDelay (buffer, mod);
        processReverb (buffer, mod);
        processCompressor (buffer, mod);

        applySmoothedGain (buffer, mod.outputGain, smoothOutputGain);

        // Safety only: clamp absurd peaks / non-finite samples (does not colour normal levels)
        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        {
            auto* data = buffer.getWritePointer (ch);

            for (int i = 0; i < n; ++i)
            {
                float x = data[i];
                if (! std::isfinite (x))
                    x = 0.0f;
                else if (x > 1.5f || x < -1.5f)
                    x = std::tanh (x); // only for runaway feedback
                data[i] = x;
            }
        }
    }
    else
    {
        // Keep LFO phases advancing while bypassed so phase stays musical when re-enabled
        advanceAndSampleLfo (0, buffer.getNumSamples());
        advanceAndSampleLfo (1, buffer.getNumSamples());
        compGrDb.store (0.0f, std::memory_order_relaxed);
        smoothInputGain = apvts.getRawParameterValue ("inputGain")->load();
        smoothOutputGain = apvts.getRawParameterValue ("outputGain")->load();
    }

    updatePeakMeter (buffer, outputPeakLinear);
}

void APatheticFXAudioProcessor::updatePeakMeter (const juce::AudioBuffer<float>& buffer,
                                                 std::atomic<float>& peakStore)
{
    float peak = 0.0f;
    const int numChannels = buffer.getNumChannels();
    const int numSamples = buffer.getNumSamples();

    for (int ch = 0; ch < numChannels; ++ch)
    {
        const float* data = buffer.getReadPointer (ch);

        for (int i = 0; i < numSamples; ++i)
            peak = juce::jmax (peak, std::abs (data[i]));
    }

    const float previous = peakStore.load (std::memory_order_relaxed);
    const float next = (peak > previous) ? peak
                                         : previous * 0.92f + peak * 0.08f;
    peakStore.store (next, std::memory_order_relaxed);
}

float APatheticFXAudioProcessor::getInputPeakDb() const noexcept
{
    const float linear = inputPeakLinear.load (std::memory_order_relaxed);

    if (linear <= 1.0e-6f)
        return -100.0f;

    return juce::Decibels::gainToDecibels (linear, -100.0f);
}

float APatheticFXAudioProcessor::getOutputPeakDb() const noexcept
{
    const float linear = outputPeakLinear.load (std::memory_order_relaxed);

    if (linear <= 1.0e-6f)
        return -100.0f;

    return juce::Decibels::gainToDecibels (linear, -100.0f);
}

float APatheticFXAudioProcessor::getLfoDisplayValue() const noexcept
{
    return lfoDisplayValue.load (std::memory_order_relaxed);
}

float APatheticFXAudioProcessor::getLfo2DisplayValue() const noexcept
{
    return lfo2DisplayValue.load (std::memory_order_relaxed);
}

float APatheticFXAudioProcessor::getCompGainReductionDb() const noexcept
{
    return compGrDb.load (std::memory_order_relaxed);
}

//==============================================================================
bool APatheticFXAudioProcessor::hasEditor() const
{
    return true;
}

juce::AudioProcessorEditor* APatheticFXAudioProcessor::createEditor()
{
    return new APatheticFXAudioProcessorEditor (*this);
}

//==============================================================================
void APatheticFXAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void APatheticFXAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new APatheticFXAudioProcessor();
}
