#pragma once

#include <JuceHeader.h>

//==============================================================================
/** Saves / loads APVTS state as XML presets in the user's app data folder. */
class PresetManager
{
public:
    explicit PresetManager (juce::AudioProcessorValueTreeState& stateToManage)
        : apvts (stateToManage)
    {
        getPresetDirectory().createDirectory();
    }

    //==============================================================================
    static juce::File getPresetDirectory()
    {
        return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                   .getChildFile ("aPathetic FX")
                   .getChildFile ("Presets");
    }

    juce::StringArray getPresetNames() const
    {
        juce::StringArray names;
        const auto dir = getPresetDirectory();

        for (const auto& entry : juce::RangedDirectoryIterator (dir, false, "*.xml", juce::File::findFiles))
            names.add (entry.getFile().getFileNameWithoutExtension());

        names.sort (true);
        return names;
    }

    bool savePreset (const juce::String& name) const
    {
        const auto trimmed = name.trim();

        if (trimmed.isEmpty())
            return false;

        auto file = getPresetFile (trimmed);
        file.getParentDirectory().createDirectory();

        if (auto xml = apvts.copyState().createXml())
        {
            xml->setAttribute ("presetName", trimmed);
            return xml->writeTo (file);
        }

        return false;
    }

    bool loadPreset (const juce::String& name) const
    {
        const auto file = getPresetFile (name);

        if (! file.existsAsFile())
            return false;

        if (auto xml = juce::XmlDocument::parse (file))
        {
            auto tree = juce::ValueTree::fromXml (*xml);

            if (! tree.isValid())
                return false;

            apvts.replaceState (tree);
            return true;
        }

        return false;
    }

    bool deletePreset (const juce::String& name) const
    {
        const auto file = getPresetFile (name);

        if (! file.existsAsFile())
            return false;

        return file.deleteFile();
    }

    /** Restores every parameter to its default value. */
    void loadInit()
    {
        for (auto* param : apvts.processor.getParameters())
            if (auto* p = dynamic_cast<juce::RangedAudioParameter*> (param))
                p->setValueNotifyingHost (p->getDefaultValue());

        currentPresetName = "Init";
    }

    /** Randomises every parameter except Bypass (keeps output gain audible). */
    void randomiseAll()
    {
        juce::Random random;
        auto* bypassParam = apvts.getParameter ("bypass");

        for (auto* param : apvts.processor.getParameters())
        {
            if (param == bypassParam)
                continue;

            if (auto* p = dynamic_cast<juce::RangedAudioParameter*> (param))
                p->setValueNotifyingHost (random.nextFloat());
        }

        if (auto* outGain = apvts.getParameter ("outputGain"))
            if (outGain->getValue() < 0.2f)
                outGain->setValueNotifyingHost (0.2f + random.nextFloat() * 0.8f);

        // Bias toward at least one effect having some mix
        const char* mixIds[] = { "chorusMix", "delayMix", "reverbMix", "drive",
                                 "phaserMix", "rotaryMix", "compMix" };
        float maxMix = 0.0f;

        for (auto* id : mixIds)
            if (auto* p = apvts.getParameter (id))
                maxMix = juce::jmax (maxMix, p->getValue());

        if (maxMix < 0.15f)
            if (auto* reverbMix = apvts.getParameter ("reverbMix"))
                reverbMix->setValueNotifyingHost (0.2f + random.nextFloat() * 0.5f);

        currentPresetName = "Random";
    }

    juce::String getCurrentPresetName() const { return currentPresetName; }
    void setCurrentPresetName (const juce::String& name) { currentPresetName = name; }

private:
    static juce::String sanitiseFileName (const juce::String& name)
    {
        return name.trim()
                   .replaceCharacter ('/', '-')
                   .replaceCharacter ('\\', '-')
                   .replaceCharacter (':', '-')
                   .replaceCharacter ('*', '-')
                   .replaceCharacter ('?', '-')
                   .replaceCharacter ('"', '\'')
                   .replaceCharacter ('<', '-')
                   .replaceCharacter ('>', '-')
                   .replaceCharacter ('|', '-');
    }

    static juce::File getPresetFile (const juce::String& name)
    {
        return getPresetDirectory().getChildFile (sanitiseFileName (name) + ".xml");
    }

    juce::AudioProcessorValueTreeState& apvts;
    juce::String currentPresetName;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PresetManager)
};
