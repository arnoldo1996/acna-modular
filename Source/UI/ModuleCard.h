#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <memory>
#include <vector>
#include "UI/Theme.h"

namespace acna::modular
{

class ModuleCard : public juce::Component
{
public:
    struct KnobSpec
    {
        juce::String id;
        std::vector<juce::String> labels;   // one per module type
    };

    ModuleCard (juce::AudioProcessorValueTreeState&, juce::String title,
                juce::String typeId, const juce::StringArray& typeNames,
                juce::Colour accent, std::array<KnobSpec, 4> specs);

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void refreshLabels();

    juce::AudioProcessorValueTreeState& apvts;
    juce::String cardTitle;
    juce::String typeParameter;
    juce::StringArray types;
    juce::Colour accentColour;
    std::array<KnobSpec, 4> knobSpecs;

    juce::ComboBox typeBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> typeAttach;
    std::vector<std::unique_ptr<theme::Knob>> knobs;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ModuleCard)
};

} // namespace acna::modular
