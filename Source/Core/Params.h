#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "DSP/Engine.h"

namespace acna::modular
{

namespace ids
{
inline constexpr auto sourceType = "src_type";
inline constexpr auto sourceTune = "src_tune";
inline constexpr auto sourceShape = "src_shape";
inline constexpr auto sourceAux = "src_aux";
inline constexpr auto sourceMix = "src_mix";

inline constexpr auto filterType = "flt_type";
inline constexpr auto filterCutoff = "flt_cutoff";
inline constexpr auto filterRes = "flt_res";
inline constexpr auto filterDrive = "flt_drive";
inline constexpr auto filterMix = "flt_mix";

inline constexpr auto shaperType = "shp_type";
inline constexpr auto shaperAmount = "shp_amount";
inline constexpr auto shaperTone = "shp_tone";
inline constexpr auto shaperBias = "shp_bias";
inline constexpr auto shaperMix = "shp_mix";

inline constexpr auto motionType = "mot_type";
inline constexpr auto motionRate = "mot_rate";
inline constexpr auto motionDepth = "mot_depth";
inline constexpr auto motionFeedback = "mot_fb";
inline constexpr auto motionMix = "mot_mix";

inline constexpr auto spaceType = "spc_type";
inline constexpr auto spaceTime = "spc_time";
inline constexpr auto spaceFeedback = "spc_fb";
inline constexpr auto spaceTone = "spc_tone";
inline constexpr auto spaceMix = "spc_mix";

inline constexpr auto ampAttack = "amp_a";
inline constexpr auto ampDecay = "amp_d";
inline constexpr auto ampSustain = "amp_s";
inline constexpr auto ampRelease = "amp_r";

inline constexpr auto modAttack = "env2_a";
inline constexpr auto modDecay = "env2_d";
inline constexpr auto modSustain = "env2_s";
inline constexpr auto modRelease = "env2_r";

inline constexpr auto lfo1Rate = "lfo1_rate";
inline constexpr auto lfo1Shape = "lfo1_shape";
inline constexpr auto lfo2Rate = "lfo2_rate";
inline constexpr auto lfo2Shape = "lfo2_shape";

inline constexpr auto glide = "glide";
inline constexpr auto master = "master";

inline juce::String routeSource (int i) { return "mod" + juce::String (i + 1) + "_src"; }
inline juce::String routeDest (int i)   { return "mod" + juce::String (i + 1) + "_dst"; }
inline juce::String routeAmount (int i) { return "mod" + juce::String (i + 1) + "_amt"; }
} // namespace ids

juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
EngineParams readEngineParams (juce::AudioProcessorValueTreeState&);

} // namespace acna::modular
