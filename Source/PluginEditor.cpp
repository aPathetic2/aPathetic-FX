#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
APatheticFXAudioProcessorEditor::APatheticFXAudioProcessorEditor (APatheticFXAudioProcessor& p)
    : AudioProcessorEditor (&p),
      audioProcessor (p),
      inputMeter (p, LevelMeter::Kind::Input),
      outputMeter (p, LevelMeter::Kind::Output)
{
    setLookAndFeel (&organLookAndFeel);
    // Harmor-class height; a bit wider so knob labels/values aren't ellipsised
    setSize (1080, 640);
    setResizable (false, false);

    titleLabel.setText ("aPathetic", juce::dontSendNotification);
    titleLabel.setFont (juce::FontOptions (20.0f).withStyle ("Bold"));
    titleLabel.setJustificationType (juce::Justification::centredLeft);
    titleLabel.setColour (juce::Label::textColourId, OrganLookAndFeel::gold());
    addAndMakeVisible (titleLabel);

    modelLabel.setText ("Effects Processor Model AP-FX", juce::dontSendNotification);
    modelLabel.setFont (juce::FontOptions (10.0f));
    modelLabel.setJustificationType (juce::Justification::centredLeft);
    modelLabel.setColour (juce::Label::textColourId, OrganLookAndFeel::silkScreen());
    addAndMakeVisible (modelLabel);

    // ---- Presets ----
    presetLabel.setText ("MEMORY", juce::dontSendNotification);
    presetLabel.setColour (juce::Label::textColourId, OrganLookAndFeel::silkScreen());
    presetLabel.setJustificationType (juce::Justification::centredRight);
    addAndMakeVisible (presetLabel);

    presetBox.setTextWhenNothingSelected ("- SELECT -");
    presetBox.setTextWhenNoChoicesAvailable ("EMPTY");
    presetBox.onChange = [this] { presetSelected(); };
    addAndMakeVisible (presetBox);

    setupTextButton (savePresetButton);
    savePresetButton.setTooltip ("Save the current effect settings as a preset");
    savePresetButton.onClick = [this] { savePresetClicked(); };

    setupTextButton (deletePresetButton);
    deletePresetButton.setTooltip ("Delete the selected preset");
    deletePresetButton.onClick = [this] { deletePresetClicked(); };

    setupTextButton (initPresetButton);
    initPresetButton.setTooltip ("Reset all parameters to defaults");
    initPresetButton.onClick = [this] { initPresetClicked(); };

    setupTextButton (randomPresetButton);
    randomPresetButton.setTooltip ("Randomise every setting");
    randomPresetButton.setColour (juce::TextButton::buttonColourId, juce::Colour (0xffe8a040));
    randomPresetButton.onClick = [this] { randomPresetClicked(); };

    bypassButton.setTooltip ("Hard bypass — audio passes through unprocessed");
    addAndMakeVisible (bypassButton);

    refreshPresetList();

    auto& apvts = audioProcessor.getAPVTS();

    setupSectionLabel (ioSectionLabel, "LEVEL");
    setupSectionLabel (compSectionLabel, "DYNAMICS  /  COMP");
    setupSectionLabel (filterSectionLabel, "DRIVE  /  TONE FILTER");
    setupSectionLabel (eqSectionLabel, "TONE  /  EQUALISER");
    setupSectionLabel (lfoSectionLabel, "LFO 1  /  MOD");
    setupSectionLabel (lfo2SectionLabel, "LFO 2  /  MOD");
    setupSectionLabel (phaserSectionLabel, "PHASER");
    setupSectionLabel (chorusSectionLabel, "CHORUS");
    setupSectionLabel (rotarySectionLabel, "ROTARY  /  LESLIE");
    setupSectionLabel (delaySectionLabel, "ECHO  /  DELAY");
    setupSectionLabel (reverbSectionLabel, "HALL  /  REVERB");

    setupSlider (inputGainSlider,  inputGainLabel,  "INPUT");
    setupSlider (outputGainSlider, outputGainLabel, "OUTPUT");
    setupSlider (compThresholdSlider, compThresholdLabel, "THR");
    setupSlider (compRatioSlider,     compRatioLabel,     "RATIO");
    setupSlider (compAttackSlider,    compAttackLabel,    "ATK");
    setupSlider (compReleaseSlider,   compReleaseLabel,   "REL");
    setupSlider (compMakeupSlider,    compMakeupLabel,    "MKUP");
    setupSlider (compMixSlider,       compMixLabel,       "MIX");

    // Dynamics values often include "dB" / "ms" / ":1" — give them full text boxes
    for (auto* s : { &compThresholdSlider, &compRatioSlider, &compAttackSlider,
                     &compReleaseSlider, &compMakeupSlider, &compMixSlider })
        s->setTextBoxStyle (juce::Slider::TextBoxBelow, false, 62, 14);
    setupSlider (driveSlider,      driveLabel,      "DRIVE");
    setupSlider (cutoffSlider,     cutoffLabel,     "CUTOFF");
    setupSlider (resonanceSlider,  resonanceLabel,  "RESO");
    setupSlider (eqBassSlider,     eqBassLabel,     "BASS");
    setupSlider (eqMidSlider,      eqMidLabel,      "MID");
    setupSlider (eqTrebleSlider,   eqTrebleLabel,   "TREBLE");
    setupSlider (eqMidFreqSlider,  eqMidFreqLabel,  "M.FREQ");
    setupSlider (lfoRateSlider,    lfoRateLabel,    "SPEED");
    setupSlider (lfoDepthSlider,   lfoDepthLabel,   "DEPTH");
    setupSlider (lfoPhaseSlider,   lfoPhaseLabel,   "PHASE");
    setupSlider (lfo2RateSlider,   lfo2RateLabel,   "SPEED");
    setupSlider (lfo2DepthSlider,  lfo2DepthLabel,  "DEPTH");
    setupSlider (lfo2PhaseSlider,  lfo2PhaseLabel,  "PHASE");
    setupSlider (phaserRateSlider,     phaserRateLabel,     "RATE");
    setupSlider (phaserDepthSlider,    phaserDepthLabel,    "DEPTH");
    setupSlider (phaserFeedbackSlider, phaserFeedbackLabel, "FDBK");
    setupSlider (phaserMixSlider,      phaserMixLabel,      "P.MIX");
    setupSlider (chorusRateSlider,  chorusRateLabel,  "RATE");
    setupSlider (chorusDepthSlider, chorusDepthLabel, "DEPTH");
    setupSlider (chorusMixSlider,   chorusMixLabel,   "C.MIX");
    setupSlider (rotarySpeedSlider,   rotarySpeedLabel,   "SPEED");
    setupSlider (rotaryAccelSlider,   rotaryAccelLabel,   "ACCEL");
    setupSlider (rotaryDepthSlider,   rotaryDepthLabel,   "DIST");
    setupSlider (rotaryBalanceSlider, rotaryBalanceLabel, "BAL");
    setupSlider (rotaryMixSlider,     rotaryMixLabel,     "R.MIX");
    setupSlider (delayTimeSlider,     delayTimeLabel,     "TIME");
    setupSlider (delayFeedbackSlider, delayFeedbackLabel, "FDBK");
    setupSlider (delayMixSlider,      delayMixLabel,      "D.MIX");
    setupSlider (reverbSizeSlider,    reverbSizeLabel,    "SIZE");
    setupSlider (reverbDampingSlider, reverbDampingLabel, "DAMP");
    setupSlider (reverbWidthSlider,   reverbWidthLabel,   "WIDTH");
    setupSlider (reverbMixSlider,     reverbMixLabel,     "R.MIX");

    cutoffSlider.setTextValueSuffix (" Hz");
    cutoffSlider.setNumDecimalPlacesToDisplay (0);
    // dB / Hz text comes from parameter formatters for EQ
    eqBassSlider.setNumDecimalPlacesToDisplay (1);
    eqMidSlider.setNumDecimalPlacesToDisplay (1);
    eqTrebleSlider.setNumDecimalPlacesToDisplay (1);
    eqMidFreqSlider.setNumDecimalPlacesToDisplay (0);
    lfoRateSlider.setTextValueSuffix (" Hz");
    lfoRateSlider.setNumDecimalPlacesToDisplay (2);
    lfoDepthSlider.setNumDecimalPlacesToDisplay (2);
    // Degree suffix comes from the parameter string formatter only (avoid "°°")
    lfoPhaseSlider.setNumDecimalPlacesToDisplay (0);
    lfo2RateSlider.setTextValueSuffix (" Hz");
    lfo2RateSlider.setNumDecimalPlacesToDisplay (2);
    lfo2DepthSlider.setNumDecimalPlacesToDisplay (2);
    lfo2PhaseSlider.setNumDecimalPlacesToDisplay (0);
    phaserRateSlider.setTextValueSuffix (" Hz");
    phaserRateSlider.setNumDecimalPlacesToDisplay (2);
    chorusRateSlider.setTextValueSuffix (" Hz");
    chorusRateSlider.setNumDecimalPlacesToDisplay (2);
    delayTimeSlider.setTextValueSuffix (" s");
    delayTimeSlider.setNumDecimalPlacesToDisplay (3);

    filterTypeLabel.setText ("TYPE", juce::dontSendNotification);
    filterTypeLabel.setJustificationType (juce::Justification::centred);
    filterTypeLabel.setColour (juce::Label::textColourId, OrganLookAndFeel::silkScreen());
    filterTypeLabel.setFont (juce::FontOptions (10.0f));
    addAndMakeVisible (filterTypeLabel);

    filterTypeBox.addItemList (juce::StringArray { "Off", "Low Pass", "High Pass", "Band Pass" }, 1);
    addAndMakeVisible (filterTypeBox);

    lfoWaveformLabel.setText ("SHAPE", juce::dontSendNotification);
    lfoWaveformLabel.setJustificationType (juce::Justification::centred);
    lfoWaveformLabel.setColour (juce::Label::textColourId, OrganLookAndFeel::silkScreen());
    lfoWaveformLabel.setFont (juce::FontOptions (10.0f));
    addAndMakeVisible (lfoWaveformLabel);

    lfoWaveformBox.addItemList (juce::StringArray { "Sine", "Saw", "Square", "Triangle", "S&H" }, 1);
    addAndMakeVisible (lfoWaveformBox);

    lfoTargetLabel.setText ("DEST", juce::dontSendNotification);
    lfoTargetLabel.setJustificationType (juce::Justification::centred);
    lfoTargetLabel.setColour (juce::Label::textColourId, OrganLookAndFeel::silkScreen());
    lfoTargetLabel.setFont (juce::FontOptions (10.0f));
    addAndMakeVisible (lfoTargetLabel);

    const juce::StringArray lfoDestinations {
        "Off", "Cutoff", "Resonance", "Drive",
        "Chorus Depth", "Chorus Mix",
        "Delay Time", "Delay Fdbk", "Delay Mix",
        "Reverb Size", "Reverb Mix", "Output",
        "Phaser Rate", "Phaser Depth", "Phaser Mix",
        "Rotary Speed", "Rotary Depth", "Rotary Mix",
        "EQ Bass", "EQ Mid", "EQ Treble",
        "Comp Thresh", "Comp Ratio", "Comp Makeup"
    };

    lfoTargetBox.addItemList (lfoDestinations, 1);
    addAndMakeVisible (lfoTargetBox);

    lfo2WaveformLabel.setText ("SHAPE", juce::dontSendNotification);
    lfo2WaveformLabel.setJustificationType (juce::Justification::centred);
    lfo2WaveformLabel.setColour (juce::Label::textColourId, OrganLookAndFeel::silkScreen());
    lfo2WaveformLabel.setFont (juce::FontOptions (10.0f));
    addAndMakeVisible (lfo2WaveformLabel);

    lfo2WaveformBox.addItemList (juce::StringArray { "Sine", "Saw", "Square", "Triangle", "S&H" }, 1);
    addAndMakeVisible (lfo2WaveformBox);

    lfo2TargetLabel.setText ("DEST", juce::dontSendNotification);
    lfo2TargetLabel.setJustificationType (juce::Justification::centred);
    lfo2TargetLabel.setColour (juce::Label::textColourId, OrganLookAndFeel::silkScreen());
    lfo2TargetLabel.setFont (juce::FontOptions (10.0f));
    addAndMakeVisible (lfo2TargetLabel);

    lfo2TargetBox.addItemList (lfoDestinations, 1);
    addAndMakeVisible (lfo2TargetBox);

    lfo2SyncButton.setTooltip ("Lock LFO 2 rate to the host tempo");
    addAndMakeVisible (lfo2SyncButton);

    lfo2DivisionLabel.setText ("NOTE", juce::dontSendNotification);
    lfo2DivisionLabel.setJustificationType (juce::Justification::centred);
    lfo2DivisionLabel.setColour (juce::Label::textColourId, OrganLookAndFeel::silkScreen());
    lfo2DivisionLabel.setFont (juce::FontOptions (10.0f));
    addAndMakeVisible (lfo2DivisionLabel);

    lfo2DivisionBox.addItemList (
        juce::StringArray { "1/1", "1/2", "1/4", "1/4.", "1/8", "1/8.", "1/8T", "1/16", "1/16.", "1/32" }, 1);
    addAndMakeVisible (lfo2DivisionBox);

    lfo2BipolarButton.setTooltip ("LFO 2 bipolar: swing around the knob (±). Off = unipolar 0…+ only.");
    addAndMakeVisible (lfo2BipolarButton);

    phaserStagesLabel.setText ("STAGES", juce::dontSendNotification);
    phaserStagesLabel.setJustificationType (juce::Justification::centred);
    phaserStagesLabel.setColour (juce::Label::textColourId, OrganLookAndFeel::silkScreen());
    phaserStagesLabel.setFont (juce::FontOptions (10.0f));
    addAndMakeVisible (phaserStagesLabel);

    phaserStagesBox.addItemList (juce::StringArray { "4", "6", "8", "12" }, 1);
    addAndMakeVisible (phaserStagesBox);

    lfoSyncButton.setTooltip ("Lock LFO rate to the host tempo (one cycle per note value)");
    addAndMakeVisible (lfoSyncButton);

    lfoDivisionLabel.setText ("NOTE", juce::dontSendNotification);
    lfoDivisionLabel.setJustificationType (juce::Justification::centred);
    lfoDivisionLabel.setColour (juce::Label::textColourId, OrganLookAndFeel::silkScreen());
    lfoDivisionLabel.setFont (juce::FontOptions (10.0f));
    addAndMakeVisible (lfoDivisionLabel);

    lfoDivisionBox.addItemList (
        juce::StringArray { "1/1", "1/2", "1/4", "1/4.", "1/8", "1/8.", "1/8T", "1/16", "1/16.", "1/32" }, 1);
    addAndMakeVisible (lfoDivisionBox);

    lfoBipolarButton.setTooltip ("Bipolar: swing around the knob (±). Off = unipolar 0…+ only.");
    addAndMakeVisible (lfoBipolarButton);

    delaySyncButton.setTooltip ("Lock delay time to the host tempo");
    addAndMakeVisible (delaySyncButton);

    delayDivisionLabel.setText ("NOTE", juce::dontSendNotification);
    delayDivisionLabel.setJustificationType (juce::Justification::centred);
    delayDivisionLabel.setColour (juce::Label::textColourId, OrganLookAndFeel::silkScreen());
    delayDivisionLabel.setFont (juce::FontOptions (10.0f));
    addAndMakeVisible (delayDivisionLabel);

    delayDivisionBox.addItemList (
        juce::StringArray { "1/1", "1/2", "1/4", "1/4.", "1/8", "1/8.", "1/8T", "1/16", "1/16.", "1/32" }, 1);
    addAndMakeVisible (delayDivisionBox);

    // Attachments
    inputGainAttachment  = std::make_unique<SliderAttachment> (apvts, "inputGain",  inputGainSlider);
    outputGainAttachment = std::make_unique<SliderAttachment> (apvts, "outputGain", outputGainSlider);
    bypassAttachment     = std::make_unique<ButtonAttachment> (apvts, "bypass", bypassButton);
    compThresholdAttachment = std::make_unique<SliderAttachment> (apvts, "compThreshold", compThresholdSlider);
    compRatioAttachment     = std::make_unique<SliderAttachment> (apvts, "compRatio",     compRatioSlider);
    compAttackAttachment    = std::make_unique<SliderAttachment> (apvts, "compAttack",    compAttackSlider);
    compReleaseAttachment   = std::make_unique<SliderAttachment> (apvts, "compRelease",   compReleaseSlider);
    compMakeupAttachment    = std::make_unique<SliderAttachment> (apvts, "compMakeup",    compMakeupSlider);
    compMixAttachment       = std::make_unique<SliderAttachment> (apvts, "compMix",       compMixSlider);
    driveAttachment      = std::make_unique<SliderAttachment> (apvts, "drive", driveSlider);
    cutoffAttachment     = std::make_unique<SliderAttachment> (apvts, "filterCutoff", cutoffSlider);
    resonanceAttachment  = std::make_unique<SliderAttachment> (apvts, "filterResonance", resonanceSlider);
    filterTypeAttachment = std::make_unique<ComboAttachment>  (apvts, "filterType", filterTypeBox);
    eqBassAttachment    = std::make_unique<SliderAttachment> (apvts, "eqBass",    eqBassSlider);
    eqMidAttachment     = std::make_unique<SliderAttachment> (apvts, "eqMid",     eqMidSlider);
    eqTrebleAttachment  = std::make_unique<SliderAttachment> (apvts, "eqTreble",  eqTrebleSlider);
    eqMidFreqAttachment = std::make_unique<SliderAttachment> (apvts, "eqMidFreq", eqMidFreqSlider);
    lfoRateAttachment     = std::make_unique<SliderAttachment> (apvts, "lfoRate",  lfoRateSlider);
    lfoDepthAttachment    = std::make_unique<SliderAttachment> (apvts, "lfoDepth", lfoDepthSlider);
    lfoPhaseAttachment    = std::make_unique<SliderAttachment> (apvts, "lfoPhase", lfoPhaseSlider);
    lfoWaveformAttachment = std::make_unique<ComboAttachment>  (apvts, "lfoWaveform", lfoWaveformBox);
    lfoTargetAttachment   = std::make_unique<ComboAttachment>  (apvts, "lfoTarget", lfoTargetBox);
    lfoSyncAttachment     = std::make_unique<ButtonAttachment> (apvts, "lfoSync", lfoSyncButton);
    lfoDivisionAttachment = std::make_unique<ComboAttachment>  (apvts, "lfoDivision", lfoDivisionBox);
    lfoBipolarAttachment  = std::make_unique<ButtonAttachment> (apvts, "lfoBipolar", lfoBipolarButton);
    lfo2RateAttachment     = std::make_unique<SliderAttachment> (apvts, "lfo2Rate",  lfo2RateSlider);
    lfo2DepthAttachment    = std::make_unique<SliderAttachment> (apvts, "lfo2Depth", lfo2DepthSlider);
    lfo2PhaseAttachment    = std::make_unique<SliderAttachment> (apvts, "lfo2Phase", lfo2PhaseSlider);
    lfo2WaveformAttachment = std::make_unique<ComboAttachment>  (apvts, "lfo2Waveform", lfo2WaveformBox);
    lfo2TargetAttachment   = std::make_unique<ComboAttachment>  (apvts, "lfo2Target", lfo2TargetBox);
    lfo2SyncAttachment     = std::make_unique<ButtonAttachment> (apvts, "lfo2Sync", lfo2SyncButton);
    lfo2DivisionAttachment = std::make_unique<ComboAttachment>  (apvts, "lfo2Division", lfo2DivisionBox);
    lfo2BipolarAttachment  = std::make_unique<ButtonAttachment> (apvts, "lfo2Bipolar", lfo2BipolarButton);
    phaserRateAttachment     = std::make_unique<SliderAttachment> (apvts, "phaserRate",     phaserRateSlider);
    phaserDepthAttachment    = std::make_unique<SliderAttachment> (apvts, "phaserDepth",    phaserDepthSlider);
    phaserFeedbackAttachment = std::make_unique<SliderAttachment> (apvts, "phaserFeedback", phaserFeedbackSlider);
    phaserMixAttachment      = std::make_unique<SliderAttachment> (apvts, "phaserMix",      phaserMixSlider);
    phaserStagesAttachment   = std::make_unique<ComboAttachment>  (apvts, "phaserStages",   phaserStagesBox);
    chorusRateAttachment  = std::make_unique<SliderAttachment> (apvts, "chorusRate",  chorusRateSlider);
    chorusDepthAttachment = std::make_unique<SliderAttachment> (apvts, "chorusDepth", chorusDepthSlider);
    chorusMixAttachment   = std::make_unique<SliderAttachment> (apvts, "chorusMix",   chorusMixSlider);
    rotarySpeedAttachment   = std::make_unique<SliderAttachment> (apvts, "rotarySpeed",   rotarySpeedSlider);
    rotaryAccelAttachment   = std::make_unique<SliderAttachment> (apvts, "rotaryAccel",   rotaryAccelSlider);
    rotaryDepthAttachment   = std::make_unique<SliderAttachment> (apvts, "rotaryDepth",   rotaryDepthSlider);
    rotaryBalanceAttachment = std::make_unique<SliderAttachment> (apvts, "rotaryBalance", rotaryBalanceSlider);
    rotaryMixAttachment     = std::make_unique<SliderAttachment> (apvts, "rotaryMix",     rotaryMixSlider);
    delayTimeAttachment     = std::make_unique<SliderAttachment> (apvts, "delayTime",     delayTimeSlider);
    delayFeedbackAttachment = std::make_unique<SliderAttachment> (apvts, "delayFeedback", delayFeedbackSlider);
    delayMixAttachment      = std::make_unique<SliderAttachment> (apvts, "delayMix",      delayMixSlider);
    delaySyncAttachment     = std::make_unique<ButtonAttachment> (apvts, "delaySync", delaySyncButton);
    delayDivisionAttachment = std::make_unique<ComboAttachment>  (apvts, "delayDivision", delayDivisionBox);
    reverbSizeAttachment    = std::make_unique<SliderAttachment> (apvts, "reverbSize",    reverbSizeSlider);
    reverbDampingAttachment = std::make_unique<SliderAttachment> (apvts, "reverbDamping", reverbDampingSlider);
    reverbWidthAttachment   = std::make_unique<SliderAttachment> (apvts, "reverbWidth",   reverbWidthSlider);
    reverbMixAttachment     = std::make_unique<SliderAttachment> (apvts, "reverbMix",     reverbMixSlider);

    addAndMakeVisible (inputMeter);
    addAndMakeVisible (outputMeter);

    startTimerHz (30);
}

APatheticFXAudioProcessorEditor::~APatheticFXAudioProcessorEditor()
{
    setLookAndFeel (nullptr);
}

//==============================================================================
void APatheticFXAudioProcessorEditor::setupSlider (juce::Slider& slider, juce::Label& label,
                                                   const juce::String& name)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 56, 14);
    slider.setColour (juce::Slider::rotarySliderFillColourId, OrganLookAndFeel::amber());
    slider.setColour (juce::Slider::rotarySliderOutlineColourId, OrganLookAndFeel::goldDim());
    addAndMakeVisible (slider);

    label.setText (name, juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    label.setColour (juce::Label::textColourId, OrganLookAndFeel::silkScreen());
    label.setFont (juce::FontOptions (10.0f));
    label.attachToComponent (&slider, false);
    addAndMakeVisible (label);
}

void APatheticFXAudioProcessorEditor::setupSectionLabel (juce::Label& label, const juce::String& text)
{
    label.setText (text, juce::dontSendNotification);
    label.setFont (juce::FontOptions (11.0f).withStyle ("Bold"));
    label.setJustificationType (juce::Justification::centredLeft);
    label.setColour (juce::Label::textColourId, OrganLookAndFeel::gold());
    addAndMakeVisible (label);
}

void APatheticFXAudioProcessorEditor::setupTextButton (juce::TextButton& button)
{
    button.setClickingTogglesState (false);
    addAndMakeVisible (button);
}

void APatheticFXAudioProcessorEditor::layoutKnobRow (juce::Rectangle<int> row,
                                                    std::initializer_list<juce::Component*> knobs)
{
    if (knobs.size() == 0)
        return;

    const int w = row.getWidth() / (int) knobs.size();

    for (auto* c : knobs)
    {
        if (c != nullptr)
            c->setBounds (row.removeFromLeft (w).reduced (2, 1).withTrimmedTop (16));
    }
}

juce::Rectangle<float> APatheticFXAudioProcessorEditor::makePanelBounds (juce::Rectangle<int> content,
                                                                         int padX, int padY)
{
    return content.expanded (padX, padY).toFloat();
}

//==============================================================================
void APatheticFXAudioProcessorEditor::paint (juce::Graphics& g)
{
    paintWoodPanel (g, getLocalBounds().toFloat());

    paintNameplate (g, nameplateBounds);
    paintControlPanel (g, ioPanelBounds);
    paintControlPanel (g, compPanelBounds);
    paintControlPanel (g, filterPanelBounds);
    paintControlPanel (g, eqPanelBounds);
    paintControlPanel (g, lfoPanelBounds);
    paintControlPanel (g, lfo2PanelBounds);

    // Compressor gain-reduction meter (amber bar, grows with GR)
    if (! compGrMeterBounds.isEmpty())
    {
        auto m = compGrMeterBounds;
        g.setColour (OrganLookAndFeel::panelInset());
        g.fillRoundedRectangle (m, 2.0f);
        g.setColour (OrganLookAndFeel::goldDim().withAlpha (0.55f));
        g.drawRoundedRectangle (m, 2.0f, 1.0f);

        const float gr = juce::jlimit (0.0f, 24.0f, audioProcessor.getCompGainReductionDb());
        const float n = gr / 24.0f;
        if (n > 0.01f)
        {
            auto fill = m.reduced (2.0f);
            fill.setWidth (juce::jmax (1.0f, fill.getWidth() * n));
            juce::ColourGradient grad (OrganLookAndFeel::amber(), fill.getX(), fill.getY(),
                                       juce::Colour (0xffff6020), fill.getRight(), fill.getY(), false);
            g.setGradientFill (grad);
            g.fillRoundedRectangle (fill, 1.5f);
        }
    }
    paintControlPanel (g, phaserPanelBounds);
    paintControlPanel (g, chorusPanelBounds);
    paintControlPanel (g, rotaryPanelBounds);
    paintControlPanel (g, delayPanelBounds);
    paintControlPanel (g, reverbPanelBounds);
    paintControlPanel (g, inputMeterBounds);
    paintControlPanel (g, outputMeterBounds);

    // Amber pilot lamps for LFO 1 / 2
    auto paintLfoPilot = [&g] (juce::Rectangle<float> bounds, float value)
    {
        if (bounds.isEmpty())
            return;

        const float intensity = juce::jlimit (0.0f, 1.0f, std::abs (value));

        g.setColour (OrganLookAndFeel::panelInset());
        g.fillEllipse (bounds);
        g.setColour (OrganLookAndFeel::goldDim());
        g.drawEllipse (bounds, 1.2f);

        if (intensity > 0.02f)
        {
            g.setColour (OrganLookAndFeel::amberGlow().withAlpha (0.25f + 0.45f * intensity));
            g.fillEllipse (bounds.expanded (3.0f * intensity));
            g.setColour (OrganLookAndFeel::amber().withAlpha (0.4f + 0.6f * intensity));
            g.fillEllipse (bounds.reduced (2.5f));
        }
        else
        {
            g.setColour (juce::Colour (0xff3a3020));
            g.fillEllipse (bounds.reduced (2.5f));
        }
    };

    paintLfoPilot (lfoPilotBounds,  audioProcessor.getLfoDisplayValue());
    paintLfoPilot (lfo2PilotBounds, audioProcessor.getLfo2DisplayValue());
}

void APatheticFXAudioProcessorEditor::paintWoodPanel (juce::Graphics& g, juce::Rectangle<float> area) const
{
    juce::ColourGradient wood (OrganLookAndFeel::woodLight(), area.getX(), area.getY(),
                               OrganLookAndFeel::woodDark(), area.getRight(), area.getBottom(), false);
    g.setGradientFill (wood);
    g.fillRect (area);

    g.setColour (juce::Colours::black.withAlpha (0.06f));
    for (float y = area.getY(); y < area.getBottom(); y += 3.0f)
        g.drawHorizontalLine ((int) y, area.getX(), area.getRight());

    g.setColour (juce::Colours::white.withAlpha (0.04f));
    for (float y = area.getY() + 1.0f; y < area.getBottom(); y += 7.0f)
        g.drawHorizontalLine ((int) y, area.getX(), area.getRight());
}

void APatheticFXAudioProcessorEditor::paintControlPanel (juce::Graphics& g, juce::Rectangle<float> area) const
{
    g.setColour (juce::Colours::black.withAlpha (0.5f));
    g.fillRoundedRectangle (area.translated (0.0f, 2.0f), 6.0f);

    juce::ColourGradient panel (juce::Colour (0xff2a221c), area.getX(), area.getY(),
                                OrganLookAndFeel::panelBlack(), area.getX(), area.getBottom(), false);
    g.setGradientFill (panel);
    g.fillRoundedRectangle (area, 6.0f);

    g.setColour (OrganLookAndFeel::goldDim().withAlpha (0.45f));
    g.drawRoundedRectangle (area.reduced (0.5f), 6.0f, 1.2f);

    g.setColour (juce::Colours::white.withAlpha (0.05f));
    g.drawRoundedRectangle (area.reduced (2.0f), 5.0f, 1.0f);
}

void APatheticFXAudioProcessorEditor::paintNameplate (juce::Graphics& g, juce::Rectangle<float> area) const
{
    juce::ColourGradient plate (juce::Colour (0xff4a3828), area.getX(), area.getY(),
                                juce::Colour (0xff2a1c12), area.getX(), area.getBottom(), false);
    g.setGradientFill (plate);
    g.fillRoundedRectangle (area, 4.0f);

    g.setColour (OrganLookAndFeel::gold());
    g.drawRoundedRectangle (area.reduced (1.0f), 4.0f, 1.5f);
    g.setColour (OrganLookAndFeel::goldDim().withAlpha (0.5f));
    g.drawRoundedRectangle (area.reduced (3.5f), 3.0f, 1.0f);
}

//==============================================================================
void APatheticFXAudioProcessorEditor::resized()
{
    // Compact Harmor-class packing (960×640)
    auto area = getLocalBounds().reduced (8);
    const int gap = 5;
    const int meterW = 38;

    // Left input meter
    {
        auto meterCol = area.removeFromLeft (meterW);
        inputMeterBounds = makePanelBounds (meterCol, 1, 1);
        inputMeter.setBounds (meterCol);
    }

    area.removeFromLeft (4);

    // Right output meter
    {
        auto meterCol = area.removeFromRight (meterW);
        outputMeterBounds = makePanelBounds (meterCol, 1, 1);
        outputMeter.setBounds (meterCol);
    }

    area.removeFromRight (4);

    // Header / nameplate + memory strip
    {
        auto header = area.removeFromTop (44);
        nameplateBounds = makePanelBounds (header, 3, 1);

        auto plate = header.reduced (6, 4);
        auto left = plate.removeFromLeft (190);
        titleLabel.setBounds (left.removeFromTop (20));
        modelLabel.setBounds (left);

        auto mem = plate;
        auto topRow = mem.removeFromTop (20);
        presetLabel.setBounds (topRow.removeFromLeft (58));
        presetBox.setBounds (topRow.removeFromLeft (130).reduced (1, 0));
        savePresetButton.setBounds (topRow.removeFromLeft (44).reduced (1, 0));
        deletePresetButton.setBounds (topRow.removeFromLeft (38).reduced (1, 0));
        initPresetButton.setBounds (topRow.removeFromLeft (42).reduced (1, 0));
        randomPresetButton.setBounds (topRow.removeFromLeft (56).reduced (1, 0));
        bypassButton.setBounds (topRow.reduced (2, 0));
    }

    area.removeFromTop (gap);

    // Band 1: Level | Dynamics | Drive/Filter | Tone EQ
    // Dynamics gets extra width (6 knobs) so labels/values aren't ellipsised
    {
        auto band = area.removeFromTop ((int) (area.getHeight() * 0.34f));
        const int totalW = band.getWidth();
        auto c0 = band.removeFromLeft (totalW * 16 / 100).reduced (1, 0); // Level
        auto c1 = band.removeFromLeft (totalW * 36 / 100).reduced (1, 0); // Dynamics (widest)
        auto c2 = band.removeFromLeft (totalW * 24 / 100).reduced (1, 0); // Drive
        auto c3 = band.reduced (1, 0);                                     // EQ

        {
            ioPanelBounds = makePanelBounds (c0, 2, 1);
            auto inner = c0.reduced (4, 2);
            ioSectionLabel.setBounds (inner.removeFromTop (12));
            inner.removeFromTop (2);
            layoutKnobRow (inner, { &inputGainSlider, &outputGainSlider });
        }

        {
            compPanelBounds = makePanelBounds (c1, 2, 1);
            auto inner = c1.reduced (4, 2);
            auto title = inner.removeFromTop (12);
            compSectionLabel.setBounds (title);
            inner.removeFromTop (2);

            // Small GR meter under title
            compGrMeterBounds = inner.removeFromTop (6).toFloat().reduced (1.0f, 0.0f);
            inner.removeFromTop (3);

            // Two rows of three knobs — each control is ~2× wider than a 6-across row
            auto topRow = inner.removeFromTop (inner.getHeight() / 2);
            auto botRow = inner;
            layoutKnobRow (topRow, {
                &compThresholdSlider, &compRatioSlider, &compAttackSlider
            });
            layoutKnobRow (botRow, {
                &compReleaseSlider, &compMakeupSlider, &compMixSlider
            });
        }

        {
            filterPanelBounds = makePanelBounds (c2, 2, 1);
            auto inner = c2.reduced (3, 2);
            filterSectionLabel.setBounds (inner.removeFromTop (12));
            inner.removeFromTop (2);

            auto knobs = inner.removeFromTop (inner.getHeight() - 32);
            layoutKnobRow (knobs, { &driveSlider, &cutoffSlider, &resonanceSlider });

            auto typeCol = inner.reduced (1, 0);
            filterTypeLabel.setBounds (typeCol.removeFromTop (10));
            filterTypeBox.setBounds (typeCol.removeFromTop (18).removeFromLeft (
                juce::jmin (110, typeCol.getWidth())));
        }

        {
            eqPanelBounds = makePanelBounds (c3, 2, 1);
            auto inner = c3.reduced (3, 2);
            eqSectionLabel.setBounds (inner.removeFromTop (12));
            inner.removeFromTop (2);
            layoutKnobRow (inner, {
                &eqBassSlider, &eqMidSlider, &eqTrebleSlider, &eqMidFreqSlider
            });
        }
    }

    area.removeFromTop (gap);

    // Band 2: LFO 1 | LFO 2
    {
        constexpr int lfoBandH = 175;
        auto band = area.removeFromTop (juce::jmin (lfoBandH, area.getHeight() - 100));
        const int half = band.getWidth() / 2;
        auto left  = band.removeFromLeft (half).reduced (2, 0);
        auto right = band.reduced (2, 0);

        auto layoutLfoPanel = [this] (juce::Rectangle<int> col,
                                      juce::Rectangle<float>& panelBounds,
                                      juce::Label& sectionLabel,
                                      juce::Rectangle<float>& pilotBounds,
                                      juce::Slider& rate, juce::Slider& depth, juce::Slider& phase,
                                      juce::Label& waveLab, juce::ComboBox& waveBox,
                                      juce::Label& destLab, juce::ComboBox& destBox,
                                      juce::ToggleButton& syncBtn, juce::ToggleButton& bipBtn,
                                      juce::Label& noteLab, juce::ComboBox& noteBox)
        {
            panelBounds = makePanelBounds (col, 2, 1);
            auto inner = col.reduced (5, 4);

            auto titleRow = inner.removeFromTop (16);
            sectionLabel.setBounds (titleRow.removeFromLeft (titleRow.getWidth() - 24));
            pilotBounds = titleRow.withSizeKeepingCentre (14, 14).toFloat();

            inner.removeFromTop (4);
            auto knobs = inner.removeFromTop (inner.getHeight() - 46);
            layoutKnobRow (knobs, { &rate, &depth, &phase });

            inner.removeFromTop (3);
            auto controls = inner;

            auto shapeCol = controls.removeFromLeft (controls.getWidth() * 22 / 100);
            auto destCol  = controls.removeFromLeft (controls.getWidth() * 32 / 100);
            auto syncCol  = controls.removeFromLeft (controls.getWidth() * 22 / 100);
            auto bipCol   = controls.removeFromLeft (controls.getWidth() / 2);
            auto noteCol  = controls;

            waveLab.setBounds (shapeCol.removeFromTop (10));
            waveBox.setBounds (shapeCol.removeFromTop (18).reduced (1, 0));

            destLab.setBounds (destCol.removeFromTop (10));
            destBox.setBounds (destCol.removeFromTop (18).reduced (1, 0));

            syncBtn.setBounds (syncCol.withTrimmedTop (10).reduced (1, 0));
            bipBtn.setBounds (bipCol.withTrimmedTop (10).reduced (1, 0));

            noteLab.setBounds (noteCol.removeFromTop (10));
            noteBox.setBounds (noteCol.removeFromTop (18).reduced (1, 0)
                                      .withWidth (juce::jmin (90, noteCol.getWidth())));
        };

        layoutLfoPanel (left, lfoPanelBounds, lfoSectionLabel, lfoPilotBounds,
                        lfoRateSlider, lfoDepthSlider, lfoPhaseSlider,
                        lfoWaveformLabel, lfoWaveformBox, lfoTargetLabel, lfoTargetBox,
                        lfoSyncButton, lfoBipolarButton, lfoDivisionLabel, lfoDivisionBox);

        layoutLfoPanel (right, lfo2PanelBounds, lfo2SectionLabel, lfo2PilotBounds,
                        lfo2RateSlider, lfo2DepthSlider, lfo2PhaseSlider,
                        lfo2WaveformLabel, lfo2WaveformBox, lfo2TargetLabel, lfo2TargetBox,
                        lfo2SyncButton, lfo2BipolarButton, lfo2DivisionLabel, lfo2DivisionBox);
    }

    area.removeFromTop (gap);

    // Band 3: Phaser | Chorus | Rotary | Delay | Reverb
    {
        auto band = area;
        const int colW = band.getWidth() / 5;

        auto c0 = band.removeFromLeft (colW).reduced (1, 0);
        auto c1 = band.removeFromLeft (colW).reduced (1, 0);
        auto c2 = band.removeFromLeft (colW).reduced (1, 0);
        auto c3 = band.removeFromLeft (colW).reduced (1, 0);
        auto c4 = band.reduced (1, 0);

        {
            phaserPanelBounds = makePanelBounds (c0, 1, 1);
            auto inner = c0.reduced (2, 2);
            phaserSectionLabel.setBounds (inner.removeFromTop (12));
            inner.removeFromTop (2);

            auto knobs = inner.removeFromTop (inner.getHeight() - 32);
            layoutKnobRow (knobs, {
                &phaserRateSlider, &phaserDepthSlider, &phaserFeedbackSlider, &phaserMixSlider
            });

            auto stages = inner.reduced (1, 0);
            phaserStagesLabel.setBounds (stages.removeFromTop (10));
            phaserStagesBox.setBounds (stages.removeFromTop (16).removeFromLeft (
                juce::jmin (72, stages.getWidth())));
        }

        {
            chorusPanelBounds = makePanelBounds (c1, 1, 1);
            auto inner = c1.reduced (2, 2);
            chorusSectionLabel.setBounds (inner.removeFromTop (12));
            inner.removeFromTop (2);
            layoutKnobRow (inner, { &chorusRateSlider, &chorusDepthSlider, &chorusMixSlider });
        }

        {
            rotaryPanelBounds = makePanelBounds (c2, 1, 1);
            auto inner = c2.reduced (2, 2);
            rotarySectionLabel.setBounds (inner.removeFromTop (12));
            inner.removeFromTop (2);
            layoutKnobRow (inner, {
                &rotarySpeedSlider, &rotaryAccelSlider, &rotaryDepthSlider,
                &rotaryBalanceSlider, &rotaryMixSlider
            });
        }

        {
            delayPanelBounds = makePanelBounds (c3, 1, 1);
            auto inner = c3.reduced (2, 2);
            delaySectionLabel.setBounds (inner.removeFromTop (12));
            inner.removeFromTop (2);

            auto knobs = inner.removeFromTop (inner.getHeight() * 50 / 100);
            layoutKnobRow (knobs, { &delayTimeSlider, &delayFeedbackSlider, &delayMixSlider });

            delaySyncButton.setBounds (inner.removeFromTop (18).reduced (1, 0));

            auto divCol = inner.reduced (1, 0);
            delayDivisionLabel.setBounds (divCol.removeFromTop (10));
            delayDivisionBox.setBounds (divCol.removeFromTop (16));
        }

        {
            reverbPanelBounds = makePanelBounds (c4, 1, 1);
            auto inner = c4.reduced (2, 2);
            reverbSectionLabel.setBounds (inner.removeFromTop (12));
            inner.removeFromTop (2);
            layoutKnobRow (inner, {
                &reverbSizeSlider, &reverbDampingSlider, &reverbWidthSlider, &reverbMixSlider
            });
        }
    }
}

void APatheticFXAudioProcessorEditor::timerCallback()
{
    inputMeter.repaint();
    outputMeter.repaint();
    repaint (lfoPilotBounds.toNearestInt().expanded (6));
    repaint (lfo2PilotBounds.toNearestInt().expanded (6));
    if (! compGrMeterBounds.isEmpty())
        repaint (compGrMeterBounds.toNearestInt().expanded (2));
}

//==============================================================================
void APatheticFXAudioProcessorEditor::refreshPresetList()
{
    ignorePresetBoxCallback = true;

    const auto previous = presetBox.getText();
    presetBox.clear (juce::dontSendNotification);

    const auto names = audioProcessor.getPresetManager().getPresetNames();
    int id = 1;

    for (const auto& name : names)
        presetBox.addItem (name, id++);

    if (previous.isNotEmpty())
    {
        const auto index = names.indexOf (previous);

        if (index >= 0)
            presetBox.setSelectedItemIndex (index, juce::dontSendNotification);
    }
    else
    {
        const auto current = audioProcessor.getPresetManager().getCurrentPresetName();
        const auto index = names.indexOf (current);

        if (index >= 0)
            presetBox.setSelectedItemIndex (index, juce::dontSendNotification);
    }

    ignorePresetBoxCallback = false;
}

void APatheticFXAudioProcessorEditor::savePresetClicked()
{
    auto* aw = new juce::AlertWindow ("Save Memory",
                                      "Enter a name for this registration:",
                                      juce::MessageBoxIconType::QuestionIcon);

    const auto suggested = audioProcessor.getPresetManager().getCurrentPresetName().isNotEmpty()
                         ? audioProcessor.getPresetManager().getCurrentPresetName()
                         : "My FX";

    aw->addTextEditor ("name", suggested, "Name:");
    aw->addButton ("Save", 1, juce::KeyPress (juce::KeyPress::returnKey));
    aw->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));

    aw->enterModalState (true, juce::ModalCallbackFunction::create (
        [this, aw] (int result)
        {
            if (result == 1)
            {
                const auto name = aw->getTextEditorContents ("name").trim();

                if (name.isNotEmpty())
                {
                    if (audioProcessor.getPresetManager().savePreset (name))
                    {
                        audioProcessor.getPresetManager().setCurrentPresetName (name);
                        refreshPresetList();

                        ignorePresetBoxCallback = true;
                        for (int i = 0; i < presetBox.getNumItems(); ++i)
                        {
                            if (presetBox.getItemText (i) == name)
                            {
                                presetBox.setSelectedItemIndex (i, juce::dontSendNotification);
                                break;
                            }
                        }
                        ignorePresetBoxCallback = false;
                    }
                    else
                    {
                        juce::AlertWindow::showMessageBoxAsync (
                            juce::MessageBoxIconType::WarningIcon,
                            "Save failed",
                            "Could not save the preset. Check the name and try again.");
                    }
                }
            }

            delete aw;
        }), true);
}

void APatheticFXAudioProcessorEditor::deletePresetClicked()
{
    const auto name = presetBox.getText();

    if (name.isEmpty())
        return;

    juce::AlertWindow::showOkCancelBox (
        juce::MessageBoxIconType::WarningIcon,
        "Delete Memory",
        "Delete preset \"" + name + "\"?",
        "Delete", "Cancel",
        this,
        juce::ModalCallbackFunction::create ([this, name] (int result)
        {
            if (result != 0)
            {
                if (audioProcessor.getPresetManager().deletePreset (name))
                {
                    clearPresetSelection();
                    refreshPresetList();
                }
            }
        }));
}

void APatheticFXAudioProcessorEditor::initPresetClicked()
{
    audioProcessor.getPresetManager().loadInit();
    clearPresetSelection();
}

void APatheticFXAudioProcessorEditor::randomPresetClicked()
{
    audioProcessor.getPresetManager().randomiseAll();
    clearPresetSelection();
}

void APatheticFXAudioProcessorEditor::presetSelected()
{
    if (ignorePresetBoxCallback)
        return;

    const auto name = presetBox.getText();

    if (name.isEmpty())
        return;

    if (audioProcessor.getPresetManager().loadPreset (name))
        audioProcessor.getPresetManager().setCurrentPresetName (name);
}

void APatheticFXAudioProcessorEditor::clearPresetSelection()
{
    ignorePresetBoxCallback = true;
    presetBox.setSelectedItemIndex (-1, juce::dontSendNotification);
    ignorePresetBoxCallback = false;
}
