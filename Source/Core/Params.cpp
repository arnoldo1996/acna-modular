#include "Core/Params.h"

namespace acna::modular
{

using APVTS = juce::AudioProcessorValueTreeState;

static void addFloat (APVTS::ParameterLayout& layout, const char* id, const char* name,
                      float min, float max, float def, float skew = 1.0f,
                      const char* suffix = "")
{
    juce::NormalisableRange<float> range (min, max, 0.0f, skew);
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { id, 1 }, name, range, def,
        juce::AudioParameterFloatAttributes().withLabel (suffix)));
}

static void addChoice (APVTS::ParameterLayout& layout, const char* id, const char* name,
                       const juce::StringArray& choices, int def)
{
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { id, 1 }, name, choices, def));
}

APVTS::ParameterLayout createLayout()
{
    APVTS::ParameterLayout layout;

    addChoice (layout, ids::sourceType, "Source", juce::StringArray (kSourceNames, kNumSources), 0);
    addFloat (layout, ids::sourceTune, "Tune", -24.0f, 24.0f, 0.0f, 1.0f, "st");
    addFloat (layout, ids::sourceShape, "Shape", 0.0f, 1.0f, 0.28f);
    addFloat (layout, ids::sourceAux, "Aux", 0.0f, 1.0f, 0.10f);
    addFloat (layout, ids::sourceMix, "Texture", 0.0f, 1.0f, 0.15f);

    addChoice (layout, ids::filterType, "Filter", juce::StringArray (kFilterNames, kNumFilters), 1);
    addFloat (layout, ids::filterCutoff, "Cutoff", 20.0f, 20000.0f, 1200.0f, 0.25f, "Hz");
    addFloat (layout, ids::filterRes, "Resonance", 0.0f, 1.0f, 0.20f);
    addFloat (layout, ids::filterDrive, "Drive", 0.0f, 1.0f, 0.10f);
    addFloat (layout, ids::filterMix, "Mix", 0.0f, 1.0f, 1.0f);

    addChoice (layout, ids::shaperType, "Shaper", juce::StringArray (kShaperNames, kNumShapers), 0);
    addFloat (layout, ids::shaperAmount, "Amount", 0.0f, 1.0f, 0.18f);
    addFloat (layout, ids::shaperTone, "Tone", 0.0f, 1.0f, 0.65f);
    addFloat (layout, ids::shaperBias, "Bias", 0.0f, 1.0f, 0.50f);
    addFloat (layout, ids::shaperMix, "Mix", 0.0f, 1.0f, 1.0f);

    addChoice (layout, ids::motionType, "Motion", juce::StringArray (kMotionNames, kNumMotions), 0);
    addFloat (layout, ids::motionRate, "Rate", 0.05f, 20.0f, 0.45f, 0.45f, "Hz");
    addFloat (layout, ids::motionDepth, "Depth", 0.0f, 1.0f, 0.45f);
    addFloat (layout, ids::motionFeedback, "Feedback", 0.0f, 0.95f, 0.18f);
    addFloat (layout, ids::motionMix, "Mix", 0.0f, 1.0f, 0.0f);

    addChoice (layout, ids::spaceType, "Space", juce::StringArray (kSpaceNames, kNumSpaces), 0);
    addFloat (layout, ids::spaceTime, "Time", 0.0f, 1.0f, 0.35f);
    addFloat (layout, ids::spaceFeedback, "Feedback", 0.0f, 0.95f, 0.30f);
    addFloat (layout, ids::spaceTone, "Tone", 0.0f, 1.0f, 0.55f);
    addFloat (layout, ids::spaceMix, "Mix", 0.0f, 1.0f, 0.0f);

    addFloat (layout, ids::ampAttack, "Attack", 0.001f, 8.0f, 0.006f, 0.35f, "s");
    addFloat (layout, ids::ampDecay, "Decay", 0.001f, 8.0f, 0.30f, 0.35f, "s");
    addFloat (layout, ids::ampSustain, "Sustain", 0.0f, 1.0f, 0.72f);
    addFloat (layout, ids::ampRelease, "Release", 0.001f, 12.0f, 0.45f, 0.35f, "s");

    addFloat (layout, ids::modAttack, "Attack", 0.001f, 8.0f, 0.004f, 0.35f, "s");
    addFloat (layout, ids::modDecay, "Decay", 0.001f, 8.0f, 0.35f, 0.35f, "s");
    addFloat (layout, ids::modSustain, "Sustain", 0.0f, 1.0f, 0.0f);
    addFloat (layout, ids::modRelease, "Release", 0.001f, 12.0f, 0.30f, 0.35f, "s");

    addFloat (layout, ids::lfo1Rate, "Rate", 0.01f, 20.0f, 0.45f, 0.45f, "Hz");
    addChoice (layout, ids::lfo1Shape, "Shape", juce::StringArray (kLfoShapeNames, kNumLfoShapes), 0);
    addFloat (layout, ids::lfo2Rate, "Rate", 0.01f, 20.0f, 0.85f, 0.45f, "Hz");
    addChoice (layout, ids::lfo2Shape, "Shape", juce::StringArray (kLfoShapeNames, kNumLfoShapes), 0);

    addFloat (layout, ids::glide, "Glide", 0.0f, 2.0f, 0.0f, 0.5f, "s");
    addFloat (layout, ids::master, "Master", 0.0f, 1.5f, 0.80f);

    for (int i = 0; i < kNumRoutes; ++i)
    {
        const int src = i == 1 ? 3 : (i == 2 ? 0 : (i == 3 ? 4 : (kNumModSources - 1)));
        const int dst = i == 1 ? 2 : (i == 2 ? 0 : (i == 3 ? 5 : (kNumModDests - 1)));
        const float amt = i == 1 ? 35.0f : (i == 2 ? 5.0f : (i == 3 ? 25.0f : 0.0f));

        addChoice (layout, ids::routeSource (i).toRawUTF8(), "Route source",
                   juce::StringArray (kModSourceNames, kNumModSources), src);
        addChoice (layout, ids::routeDest (i).toRawUTF8(), "Route destination",
                   juce::StringArray (kModDestNames, kNumModDests), dst);
        addFloat (layout, ids::routeAmount (i).toRawUTF8(), "Route depth", -100.0f, 100.0f, amt, 1.0f, "%");
    }

    return layout;
}

EngineParams readEngineParams (APVTS& apvts)
{
    EngineParams p;

    auto raw = [&apvts] (const juce::String& id) -> float
    {
        if (auto* v = apvts.getRawParameterValue (id))
            return v->load();
        return 0.0f;
    };

    p.sourceType = juce::jlimit (0, kNumSources - 1, (int) raw (ids::sourceType));
    p.sourceTune = raw (ids::sourceTune);
    p.sourceShape = raw (ids::sourceShape);
    p.sourceAux = raw (ids::sourceAux);
    p.sourceMix = raw (ids::sourceMix);

    p.filterType = juce::jlimit (0, kNumFilters - 1, (int) raw (ids::filterType));
    p.filterCutoff = raw (ids::filterCutoff);
    p.filterRes = raw (ids::filterRes);
    p.filterDrive = raw (ids::filterDrive);
    p.filterMix = raw (ids::filterMix);

    p.shaperType = juce::jlimit (0, kNumShapers - 1, (int) raw (ids::shaperType));
    p.shaperAmount = raw (ids::shaperAmount);
    p.shaperTone = raw (ids::shaperTone);
    p.shaperBias = raw (ids::shaperBias);
    p.shaperMix = raw (ids::shaperMix);

    p.motionType = juce::jlimit (0, kNumMotions - 1, (int) raw (ids::motionType));
    p.motionRate = raw (ids::motionRate);
    p.motionDepth = raw (ids::motionDepth);
    p.motionFeedback = raw (ids::motionFeedback);
    p.motionMix = raw (ids::motionMix);

    p.spaceType = juce::jlimit (0, kNumSpaces - 1, (int) raw (ids::spaceType));
    p.spaceTime = raw (ids::spaceTime);
    p.spaceFeedback = raw (ids::spaceFeedback);
    p.spaceTone = raw (ids::spaceTone);
    p.spaceMix = raw (ids::spaceMix);

    p.ampAttack = raw (ids::ampAttack);
    p.ampDecay = raw (ids::ampDecay);
    p.ampSustain = raw (ids::ampSustain);
    p.ampRelease = raw (ids::ampRelease);

    p.modAttack = raw (ids::modAttack);
    p.modDecay = raw (ids::modDecay);
    p.modSustain = raw (ids::modSustain);
    p.modRelease = raw (ids::modRelease);

    p.lfo1Rate = raw (ids::lfo1Rate);
    p.lfo1Shape = juce::jlimit (0, kNumLfoShapes - 1, (int) raw (ids::lfo1Shape));
    p.lfo2Rate = raw (ids::lfo2Rate);
    p.lfo2Shape = juce::jlimit (0, kNumLfoShapes - 1, (int) raw (ids::lfo2Shape));

    p.glide = raw (ids::glide);
    p.master = raw (ids::master);

    for (int i = 0; i < kNumRoutes; ++i)
    {
        p.routes[i].source = juce::jlimit (0, kNumModSources - 1, (int) raw (ids::routeSource (i)));
        p.routes[i].destination = juce::jlimit (0, kNumModDests - 1, (int) raw (ids::routeDest (i)));
        p.routes[i].amount = raw (ids::routeAmount (i));
    }

    return p;
}

} // namespace acna::modular
