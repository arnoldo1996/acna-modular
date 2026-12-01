#include <juce_audio_basics/juce_audio_basics.h>
#include <cmath>
#include <iostream>
#include <memory>
#include "DSP/Engine.h"
#include "DSP/Patch.h"

using namespace acna::modular;

static bool finite (const juce::AudioBuffer<float>& b)
{
    for (int c = 0; c < b.getNumChannels(); ++c)
        for (int i = 0; i < b.getNumSamples(); ++i)
            if (! std::isfinite (b.getSample (c, i)))
                return false;
    return true;
}

static float runPatch (Engine& engine, Patch patch, int blocks, bool note)
{
    engine.reset();
    engine.setPatch (std::make_shared<Patch> (std::move (patch)));
    engine.prepare (48000.0, 512);

    juce::AudioBuffer<float> buffer (2, 512);
    juce::MidiBuffer midi;
    if (note)
        midi.addEvent (juce::MidiMessage::noteOn (1, 60, 0.8f), 0);

    float peak = 0.0f;
    for (int i = 0; i < blocks; ++i)
    {
        buffer.clear();
        if (i > 0) midi.clear();
        engine.process (buffer, midi, 120.0);
        if (! finite (buffer))
            return -1.0f;
        peak = juce::jmax (peak, buffer.getMagnitude (0, buffer.getNumSamples()));
    }
    return peak;
}

int main()
{
    Engine engine;
    bool ok = true;

    std::cout << "ACNA MODULAR — node graph tests\n";

    for (int i = 0; i < numFactoryPatches(); ++i)
    {
        const float peak = runPatch (engine, makeFactoryPatch (i), 12, true);
        if (peak < 1.0e-4f)
        {
            std::cout << "  [fail] factory " << factoryPatchName (i) << " peak " << peak << "\n";
            ok = false;
        }
        else
        {
            std::cout << "  [ok] factory " << factoryPatchName (i) << " peak " << peak << "\n";
        }
    }

    // Every node type in one finite chain: noise -> att -> delay -> reverb -> mix -> out
    Patch fx;
    const int key = fx.addNode (NodeType::key, 20, 20);
    const int noise = fx.addNode (NodeType::noise, 200, 20);
    const int att = fx.addNode (NodeType::att, 380, 20);
    const int dly = fx.addNode (NodeType::delay, 560, 20);
    const int rev = fx.addNode (NodeType::reverb, 740, 20);
    const int mix = fx.addNode (NodeType::mix4, 920, 20);
    const int vcf = fx.addNode (NodeType::vcf, 1100, 20);
    const int vca = fx.addNode (NodeType::vca, 1300, 20);
    const int out = fx.addNode (NodeType::output, 1500, 20);
    const int lfo = fx.addNode (NodeType::lfo, 380, 260);

    fx.connect (key, 1, vca, 1);
    fx.connect (noise, 0, dly, 0);
    fx.connect (dly, 0, rev, 0);
    fx.connect (rev, 0, mix, 0);
    fx.connect (mix, 0, vcf, 0);
    fx.connect (vcf, 0, vca, 0);
    fx.connect (vca, 0, out, 0);
    fx.connect (lfo, 0, att, 0);
    fx.connect (att, 0, vcf, 1);

    const float fxPeak = runPatch (engine, fx, 20, true);
    if (fxPeak < 1.0e-4f)
    {
        std::cout << "  [fail] full node chain peak " << fxPeak << "\n";
        ok = false;
    }
    else
    {
        std::cout << "  [ok] full node chain peak " << fxPeak << "\n";
    }

    // Cycle rejection
    Patch cycle = makeInitPatch();
    const auto* vcfNode = cycle.findNode (cycle.nodes[2].id);
    const auto* vcaNode = cycle.findNode (cycle.nodes[3].id);
    if (vcfNode != nullptr && vcaNode != nullptr)
    {
        if (cycle.connect (vcaNode->id, 0, vcfNode->id, 0))
        {
            std::cout << "  [fail] cycle was accepted\n";
            ok = false;
        }
        else
        {
            std::cout << "  [ok] cycle rejected\n";
        }
    }

    // Serialisation round trip
    const auto tree = fx.toValueTree();
    const auto restored = Patch::fromValueTree (tree);
    if (restored.nodes.size() != fx.nodes.size()
        || restored.connections.size() != fx.connections.size())
    {
        std::cout << "  [fail] state round trip\n";
        ok = false;
    }
    else
    {
        std::cout << "  [ok] state round trip\n";
    }

    if (ok)
    {
        std::cout << "\nALL NODE GRAPH TESTS PASSED\n";
        return 0;
    }

    std::cout << "\nNODE GRAPH TESTS FAILED\n";
    return 1;
}
