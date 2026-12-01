#include <juce_audio_basics/juce_audio_basics.h>
#include <cmath>
#include <iostream>
#include "DSP/Engine.h"

using namespace acna::modular;

static bool blockIsFinite (const juce::AudioBuffer<float>& b)
{
    for (int c = 0; c < b.getNumChannels(); ++c)
        for (int i = 0; i < b.getNumSamples(); ++i)
            if (! std::isfinite (b.getSample (c, i)))
                return false;
    return true;
}

static float peakOf (const juce::AudioBuffer<float>& b)
{
    return b.getMagnitude (0, b.getNumSamples());
}

int main()
{
    constexpr double sr = 48000.0;
    constexpr int blockSize = 512;

    Engine engine;
    engine.prepare (sr, blockSize);

    EngineParams p;
    p.ampAttack = 0.002f;
    p.ampDecay = 0.25f;
    p.ampSustain = 0.8f;
    p.ampRelease = 0.2f;
    p.modAttack = 0.001f;
    p.modDecay = 0.3f;
    p.modSustain = 0.0f;
    p.modRelease = 0.2f;
    p.master = 0.8f;

    bool ok = true;
    auto fail = [&ok] (const juce::String& msg)
    {
        std::cout << "  [fail] " << msg << "\n";
        ok = false;
    };

    auto render = [&] (int note, int blocks, float& peak)
    {
        juce::AudioBuffer<float> buffer (2, blockSize);
        juce::MidiBuffer midi;
        midi.addEvent (juce::MidiMessage::noteOn (1, note, 0.8f), 0);
        peak = 0.0f;

        for (int b = 0; b < blocks; ++b)
        {
            buffer.clear();
            if (b > 0) midi.clear();
            engine.process (buffer, midi, 120.0);
            if (! blockIsFinite (buffer)) { fail ("non-finite output"); return; }
            peak = juce::jmax (peak, peakOf (buffer));
        }
    };

    std::cout << "ACNA MODULAR — engine tests\n";

    for (int type = 0; type < kNumSources; ++type)
    {
        engine.reset();
        p.sourceType = type;
        p.sourceShape = 0.45f;
        p.filterCutoff = 2400.0f;
        p.filterRes = 0.3f;
        p.filterMix = 1.0f;
        p.motionMix = 0.0f;
        p.spaceMix = 0.0f;
        engine.setParams (p);

        float peak = 0.0f;
        render (60, 8, peak);
        if (peak < 1.0e-4f) fail ("silent source " + juce::String (kSourceNames[type]));
        std::cout << "  [ok] source " << kSourceNames[type] << " peak " << peak << "\n";
        engine.allNotesOff();
    }

    for (int type = 0; type < kNumFilters; ++type)
    {
        engine.reset();
        p.sourceType = 0;
        p.filterType = type;
        p.filterCutoff = 1500.0f;
        p.filterRes = 0.92f;
        p.filterDrive = 0.5f;
        p.motionMix = 0.0f;
        p.spaceMix = 0.0f;
        engine.setParams (p);
        float peak = 0.0f;
        render (55, 8, peak);
        std::cout << "  [ok] filter " << kFilterNames[type] << "\n";
        engine.allNotesOff();
    }

    for (int type = 0; type < kNumShapers; ++type)
    {
        engine.reset();
        p.filterType = 1;
        p.filterRes = 0.2f;
        p.shaperType = type;
        p.shaperAmount = 0.7f;
        p.shaperMix = 1.0f;
        p.motionMix = 0.0f;
        p.spaceMix = 0.0f;
        engine.setParams (p);
        float peak = 0.0f;
        render (60, 6, peak);
        std::cout << "  [ok] shaper " << kShaperNames[type] << "\n";
        engine.allNotesOff();
    }

    for (int type = 0; type < kNumMotions; ++type)
    {
        engine.reset();
        p.shaperType = 0;
        p.motionType = type;
        p.motionMix = 0.7f;
        p.motionDepth = 0.8f;
        p.motionRate = 4.0f;
        p.spaceMix = 0.0f;
        engine.setParams (p);
        float peak = 0.0f;
        render (60, 8, peak);
        std::cout << "  [ok] motion " << kMotionNames[type] << "\n";
        engine.allNotesOff();
    }

    for (int type = 0; type < kNumSpaces; ++type)
    {
        engine.reset();
        p.motionMix = 0.0f;
        p.spaceType = type;
        p.spaceMix = 0.8f;
        p.spaceTime = 0.6f;
        p.spaceFeedback = 0.5f;
        engine.setParams (p);
        float peak = 0.0f;
        render (60, 10, peak);
        std::cout << "  [ok] space " << kSpaceNames[type] << "\n";
        engine.allNotesOff();
    }

    // Modulation matrix sanity: LFO -> cutoff and envelope -> pitch.
    engine.reset();
    p.spaceMix = 0.0f;
    p.motionMix = 0.0f;
    p.routes[0] = { 0, 2, 60.0f };
    p.routes[1] = { 3, 0, 40.0f };
    engine.setParams (p);
    float peak = 0.0f;
    render (48, 10, peak);
    std::cout << "  [ok] modulation matrix\n";
    engine.allNotesOff();

    if (ok)
    {
        std::cout << "\nALL ENGINE TESTS PASSED\n";
        return 0;
    }

    std::cout << "\nENGINE TESTS FAILED\n";
    return 1;
}
