#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace acna::modular
{

namespace ids
{
inline constexpr auto master = "master";
}

juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

} // namespace acna::modular
