#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <memory>
#include "UI/Theme.h"

namespace acna::modular
{

class ModPanel : public juce::Component
{
public:
    explicit ModPanel (juce::AudioProcessorValueTreeState&);
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    juce::AudioProcessorValueTreeState& apvts;

    theme::Knob lfo1Rate, lfo2Rate;
    juce::ComboBox lfo1Shape, lfo2Shape;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> lfo1ShapeAttach, lfo2ShapeAttach;

    std::array<std::unique_ptr<theme::Knob>, 4> ampEnv;
    std::array<std::unique_ptr<theme::Knob>, 4> modEnv;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ModPanel)
};

} // namespace acna::modular
