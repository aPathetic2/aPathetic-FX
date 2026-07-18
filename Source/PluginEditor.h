#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "OrganLookAndFeel.h"

//==============================================================================
/** Vertical peak meter: display range -inf (-60 floor) to +6 dB. */
class LevelMeter final : public juce::Component
{
public:
    enum class Kind { Input, Output };

    LevelMeter (APatheticFXAudioProcessor& processorIn, Kind kindIn)
        : processor (processorIn), kind (kindIn) {}

    void paint (juce::Graphics& g) override
    {
        auto bounds = getLocalBounds().toFloat().reduced (2.0f);

        g.setColour (OrganLookAndFeel::panelInset());
        g.fillRoundedRectangle (bounds, 4.0f);
        g.setColour (OrganLookAndFeel::goldDim().withAlpha (0.6f));
        g.drawRoundedRectangle (bounds, 4.0f, 1.0f);

        auto meter = bounds.reduced (6.0f, 18.0f);
        const float topDb = 6.0f;
        const float bottomDb = -60.0f;

        auto dbToY = [&] (float db) -> float
        {
            const float n = juce::jlimit (0.0f, 1.0f, (db - bottomDb) / (topDb - bottomDb));
            return meter.getBottom() - n * meter.getHeight();
        };

        g.setColour (juce::Colour (0xff0a0806));
        g.fillRoundedRectangle (meter, 2.0f);

        const float levelDb = (kind == Kind::Input) ? processor.getInputPeakDb()
                                                    : processor.getOutputPeakDb();
        const float clippedDb = juce::jmin (levelDb, topDb);
        const float y = (levelDb <= bottomDb + 0.01f) ? meter.getBottom() : dbToY (clippedDb);
        auto fill = meter.withTop (y);

        if (fill.getHeight() > 0.5f)
        {
            const bool hot = levelDb >= 0.0f;
            juce::ColourGradient grad (hot ? juce::Colour (0xffff3030) : OrganLookAndFeel::amberGlow(),
                                       fill.getX(), fill.getBottom(),
                                       hot ? juce::Colour (0xffffa000) : OrganLookAndFeel::amber(),
                                       fill.getX(), fill.getY(), false);
            g.setGradientFill (grad);
            g.fillRoundedRectangle (fill, 2.0f);
        }

        g.setFont (juce::FontOptions (9.0f));
        const float marks[] = { 6.0f, 0.0f, -6.0f, -12.0f, -24.0f, -48.0f };

        for (float db : marks)
        {
            const float my = dbToY (db);
            g.setColour (OrganLookAndFeel::goldDim().withAlpha (0.7f));
            g.drawHorizontalLine ((int) my, meter.getX(), meter.getRight());

            juce::String text = (db > 0.0f ? "+" : "") + juce::String ((int) db);
            g.setColour (OrganLookAndFeel::silkScreen());
            g.drawText (text, juce::Rectangle<float> (bounds.getX(), my - 6.0f,
                                                      bounds.getWidth(), 12.0f),
                        juce::Justification::centred, false);
        }

        g.setColour (OrganLookAndFeel::silkScreen().withAlpha (0.85f));
        g.setFont (juce::FontOptions (8.0f));
        g.drawText ("-inf", bounds.removeFromBottom (14.0f), juce::Justification::centred, false);

        g.setFont (juce::FontOptions (9.0f).withStyle ("Bold"));
        g.setColour (OrganLookAndFeel::gold());
        g.drawText (kind == Kind::Input ? "IN" : "OUT",
                    bounds.removeFromTop (14.0f), juce::Justification::centred, false);
    }

private:
    APatheticFXAudioProcessor& processor;
    Kind kind;
};

//==============================================================================
class APatheticFXAudioProcessorEditor : public juce::AudioProcessorEditor,
                                        private juce::Timer
{
public:
    explicit APatheticFXAudioProcessorEditor (APatheticFXAudioProcessor&);
    ~APatheticFXAudioProcessorEditor() override;

    //==============================================================================
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    //==============================================================================
    void timerCallback() override;
    void setupSlider (juce::Slider& slider, juce::Label& label, const juce::String& name);
    void setupSectionLabel (juce::Label& label, const juce::String& text);
    void setupTextButton (juce::TextButton& button);
    void layoutKnobRow (juce::Rectangle<int> row, std::initializer_list<juce::Component*> knobs);
    void paintWoodPanel (juce::Graphics& g, juce::Rectangle<float> area) const;
    void paintControlPanel (juce::Graphics& g, juce::Rectangle<float> area) const;
    void paintNameplate (juce::Graphics& g, juce::Rectangle<float> area) const;

    static juce::Rectangle<float> makePanelBounds (juce::Rectangle<int> content,
                                                   int padX = 6, int padY = 4);

    void refreshPresetList();
    void savePresetClicked();
    void deletePresetClicked();
    void initPresetClicked();
    void randomPresetClicked();
    void presetSelected();
    void clearPresetSelection();

    APatheticFXAudioProcessor& audioProcessor;
    OrganLookAndFeel organLookAndFeel;

    // Header / presets
    juce::Label titleLabel;
    juce::Label modelLabel;
    juce::Label presetLabel;
    juce::ComboBox presetBox;
    juce::TextButton savePresetButton { "SAVE" };
    juce::TextButton deletePresetButton { "DEL" };
    juce::TextButton initPresetButton { "INIT" };
    juce::TextButton randomPresetButton { "RANDOM" };
    juce::ToggleButton bypassButton { "BYPASS" };
    bool ignorePresetBoxCallback = false;

    // Input / output
    juce::Label ioSectionLabel;
    juce::Slider inputGainSlider, outputGainSlider;
    juce::Label  inputGainLabel,  outputGainLabel;

    // Dynamics (compressor / limiter)
    juce::Label compSectionLabel;
    juce::Slider compThresholdSlider, compRatioSlider, compAttackSlider,
                 compReleaseSlider, compMakeupSlider, compMixSlider;
    juce::Label  compThresholdLabel,  compRatioLabel,  compAttackLabel,
                 compReleaseLabel,  compMakeupLabel,  compMixLabel;
    juce::Rectangle<float> compGrMeterBounds; // gain-reduction pilot strip

    // Drive / filter
    juce::Label filterSectionLabel;
    juce::Slider driveSlider, cutoffSlider, resonanceSlider;
    juce::Label  driveLabel,  cutoffLabel,  resonanceLabel;
    juce::ComboBox filterTypeBox;
    juce::Label    filterTypeLabel;

    // Tone EQ
    juce::Label eqSectionLabel;
    juce::Slider eqBassSlider, eqMidSlider, eqTrebleSlider, eqMidFreqSlider;
    juce::Label  eqBassLabel,  eqMidLabel,  eqTrebleLabel,  eqMidFreqLabel;

    // LFO 1 / modulation
    juce::Label lfoSectionLabel;
    juce::Slider lfoRateSlider, lfoDepthSlider, lfoPhaseSlider;
    juce::Label  lfoRateLabel,  lfoDepthLabel,  lfoPhaseLabel;
    juce::ComboBox lfoWaveformBox, lfoTargetBox, lfoDivisionBox;
    juce::Label    lfoWaveformLabel, lfoTargetLabel, lfoDivisionLabel;
    juce::ToggleButton lfoSyncButton { "SYNC" };
    juce::ToggleButton lfoBipolarButton { "BIPOLAR" };
    juce::Rectangle<float> lfoPilotBounds;

    // LFO 2 / second modulation bus
    juce::Label lfo2SectionLabel;
    juce::Slider lfo2RateSlider, lfo2DepthSlider, lfo2PhaseSlider;
    juce::Label  lfo2RateLabel,  lfo2DepthLabel,  lfo2PhaseLabel;
    juce::ComboBox lfo2WaveformBox, lfo2TargetBox, lfo2DivisionBox;
    juce::Label    lfo2WaveformLabel, lfo2TargetLabel, lfo2DivisionLabel;
    juce::ToggleButton lfo2SyncButton { "SYNC" };
    juce::ToggleButton lfo2BipolarButton { "BIPOLAR" };
    juce::Rectangle<float> lfo2PilotBounds;

    // Phaser
    juce::Label phaserSectionLabel;
    juce::Slider phaserRateSlider, phaserDepthSlider, phaserFeedbackSlider, phaserMixSlider;
    juce::Label  phaserRateLabel,  phaserDepthLabel,  phaserFeedbackLabel,  phaserMixLabel;
    juce::ComboBox phaserStagesBox;
    juce::Label    phaserStagesLabel;

    // Chorus
    juce::Label chorusSectionLabel;
    juce::Slider chorusRateSlider, chorusDepthSlider, chorusMixSlider;
    juce::Label  chorusRateLabel,  chorusDepthLabel,  chorusMixLabel;

    // Rotary / Leslie
    juce::Label rotarySectionLabel;
    juce::Slider rotarySpeedSlider, rotaryAccelSlider, rotaryDepthSlider, rotaryBalanceSlider, rotaryMixSlider;
    juce::Label  rotarySpeedLabel,  rotaryAccelLabel,  rotaryDepthLabel,  rotaryBalanceLabel,  rotaryMixLabel;

    // Delay
    juce::Label delaySectionLabel;
    juce::Slider delayTimeSlider, delayFeedbackSlider, delayMixSlider;
    juce::Label  delayTimeLabel,  delayFeedbackLabel,  delayMixLabel;
    juce::ToggleButton delaySyncButton { "SYNC" };
    juce::ComboBox delayDivisionBox;
    juce::Label    delayDivisionLabel;

    // Reverb
    juce::Label reverbSectionLabel;
    juce::Slider reverbSizeSlider, reverbDampingSlider, reverbWidthSlider, reverbMixSlider;
    juce::Label  reverbSizeLabel,  reverbDampingLabel,  reverbWidthLabel,  reverbMixLabel;

    LevelMeter inputMeter;
    LevelMeter outputMeter;

    // Painted panel regions
    juce::Rectangle<float> nameplateBounds;
    juce::Rectangle<float> inputMeterBounds;
    juce::Rectangle<float> outputMeterBounds;
    juce::Rectangle<float> ioPanelBounds;
    juce::Rectangle<float> compPanelBounds;
    juce::Rectangle<float> filterPanelBounds;
    juce::Rectangle<float> eqPanelBounds;
    juce::Rectangle<float> lfoPanelBounds;
    juce::Rectangle<float> lfo2PanelBounds;
    juce::Rectangle<float> phaserPanelBounds;
    juce::Rectangle<float> chorusPanelBounds;
    juce::Rectangle<float> rotaryPanelBounds;
    juce::Rectangle<float> delayPanelBounds;
    juce::Rectangle<float> reverbPanelBounds;

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAttachment  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

    std::unique_ptr<SliderAttachment> inputGainAttachment;
    std::unique_ptr<SliderAttachment> outputGainAttachment;
    std::unique_ptr<ButtonAttachment> bypassAttachment;
    std::unique_ptr<SliderAttachment> compThresholdAttachment;
    std::unique_ptr<SliderAttachment> compRatioAttachment;
    std::unique_ptr<SliderAttachment> compAttackAttachment;
    std::unique_ptr<SliderAttachment> compReleaseAttachment;
    std::unique_ptr<SliderAttachment> compMakeupAttachment;
    std::unique_ptr<SliderAttachment> compMixAttachment;
    std::unique_ptr<SliderAttachment> driveAttachment;
    std::unique_ptr<SliderAttachment> cutoffAttachment;
    std::unique_ptr<SliderAttachment> resonanceAttachment;
    std::unique_ptr<ComboAttachment>  filterTypeAttachment;
    std::unique_ptr<SliderAttachment> eqBassAttachment;
    std::unique_ptr<SliderAttachment> eqMidAttachment;
    std::unique_ptr<SliderAttachment> eqTrebleAttachment;
    std::unique_ptr<SliderAttachment> eqMidFreqAttachment;
    std::unique_ptr<SliderAttachment> lfoRateAttachment;
    std::unique_ptr<SliderAttachment> lfoDepthAttachment;
    std::unique_ptr<SliderAttachment> lfoPhaseAttachment;
    std::unique_ptr<ComboAttachment>  lfoWaveformAttachment;
    std::unique_ptr<ComboAttachment>  lfoTargetAttachment;
    std::unique_ptr<ButtonAttachment> lfoSyncAttachment;
    std::unique_ptr<ComboAttachment>  lfoDivisionAttachment;
    std::unique_ptr<ButtonAttachment> lfoBipolarAttachment;
    std::unique_ptr<SliderAttachment> lfo2RateAttachment;
    std::unique_ptr<SliderAttachment> lfo2DepthAttachment;
    std::unique_ptr<SliderAttachment> lfo2PhaseAttachment;
    std::unique_ptr<ComboAttachment>  lfo2WaveformAttachment;
    std::unique_ptr<ComboAttachment>  lfo2TargetAttachment;
    std::unique_ptr<ButtonAttachment> lfo2SyncAttachment;
    std::unique_ptr<ComboAttachment>  lfo2DivisionAttachment;
    std::unique_ptr<ButtonAttachment> lfo2BipolarAttachment;
    std::unique_ptr<SliderAttachment> phaserRateAttachment;
    std::unique_ptr<SliderAttachment> phaserDepthAttachment;
    std::unique_ptr<SliderAttachment> phaserFeedbackAttachment;
    std::unique_ptr<SliderAttachment> phaserMixAttachment;
    std::unique_ptr<ComboAttachment>  phaserStagesAttachment;
    std::unique_ptr<SliderAttachment> chorusRateAttachment;
    std::unique_ptr<SliderAttachment> chorusDepthAttachment;
    std::unique_ptr<SliderAttachment> chorusMixAttachment;
    std::unique_ptr<SliderAttachment> rotarySpeedAttachment;
    std::unique_ptr<SliderAttachment> rotaryAccelAttachment;
    std::unique_ptr<SliderAttachment> rotaryDepthAttachment;
    std::unique_ptr<SliderAttachment> rotaryBalanceAttachment;
    std::unique_ptr<SliderAttachment> rotaryMixAttachment;
    std::unique_ptr<SliderAttachment> delayTimeAttachment;
    std::unique_ptr<SliderAttachment> delayFeedbackAttachment;
    std::unique_ptr<SliderAttachment> delayMixAttachment;
    std::unique_ptr<ButtonAttachment> delaySyncAttachment;
    std::unique_ptr<ComboAttachment>  delayDivisionAttachment;
    std::unique_ptr<SliderAttachment> reverbSizeAttachment;
    std::unique_ptr<SliderAttachment> reverbDampingAttachment;
    std::unique_ptr<SliderAttachment> reverbWidthAttachment;
    std::unique_ptr<SliderAttachment> reverbMixAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (APatheticFXAudioProcessorEditor)
};
