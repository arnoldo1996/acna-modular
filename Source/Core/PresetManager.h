#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <functional>
#include <vector>

namespace acna::modular
{

class PresetManager
{
public:
    struct Entry
    {
        juce::String name;
        juce::String category;
        bool factory = false;
        juce::File file;
    };

    explicit PresetManager (juce::AudioProcessorValueTreeState&);

    void refresh();
    const std::vector<Entry>& entries() const { return items; }

    int currentIndex() const { return current; }
    juce::String currentName() const;

    bool loadIndex (int index);
    void step (int delta);
    bool saveCurrent (const juce::String& name, const juce::String& category = "User");
    bool loadFile (const juce::File&);
    bool deleteIndex (int index);

    juce::File presetDirectory() const;

    std::function<void()> onChange;

private:
    void applyFactory (int index);
    void resetToDefaults();
    void notify();

    juce::AudioProcessorValueTreeState& apvts;
    std::vector<Entry> items;
    int current = -1;
    juce::String currentPresetName { "Init Patch" };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PresetManager)
};

} // namespace acna::modular
