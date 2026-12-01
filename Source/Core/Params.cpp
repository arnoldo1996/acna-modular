#include "Core/Params.h"

namespace acna::modular
{

juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ids::master, 1 }, "Master",
        juce::NormalisableRange<float> (0.0f, 1.5f, 0.0f, 1.0f), 0.80f));

    return layout;
}

} // namespace acna::modular
