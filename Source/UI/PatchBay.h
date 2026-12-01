#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <memory>
#include <vector>
#include "UI/Theme.h"

namespace acna::modular
{

class PatchBay : public juce::Component
{
public:
    explicit PatchBay (juce::AudioProcessorValueTreeState&);
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    struct Row
    {
        Row (juce::AudioProcessorValueTreeState&, int index);
        juce::ComboBox source, destination;
        juce::Slider depth;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> sourceAttach, destAttach;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> depthAttach;
    };

    juce::AudioProcessorValueTreeState& apvts;
    std::vector<std::unique_ptr<Row>> rows;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PatchBay)
};

} // namespace acna::modular
