#include <juce_audio_basics/juce_audio_basics.h>
#include <cmath>
#include <iostream>
#include <memory>
#include "DSP/Engine.h"
#include "DSP/Patch.h"
#include <juce_audio_formats/juce_audio_formats.h>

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

    // ACNA module bank: every new oscillator and effect in one chain
    Patch bank;
    const int a = bank.addNode (NodeType::abyss, 20, 20);
    const int f = bank.addNode (NodeType::fracture, 20, 200);
    const int m = bank.addNode (NodeType::mutant, 20, 380);
    const int sc = bank.addNode (NodeType::subcore, 20, 560);
    const int bm = bank.addNode (NodeType::mix4, 250, 200);
    const int dr = bank.addNode (NodeType::drive, 480, 40);
    const int cr = bank.addNode (NodeType::crush, 480, 220);
    const int tp = bank.addNode (NodeType::tape, 480, 400);
    const int cho = bank.addNode (NodeType::chorus, 710, 40);
    const int pha = bank.addNode (NodeType::phaser, 710, 220);
    const int fla = bank.addNode (NodeType::flanger, 710, 400);
    const int res = bank.addNode (NodeType::resonator, 940, 40);
    const int par = bank.addNode (NodeType::particle, 940, 220);
    const int cmp = bank.addNode (NodeType::comp, 940, 400);
    const int out2 = bank.addNode (NodeType::output, 1170, 220);

    bank.connect (a, 0, bm, 0);
    bank.connect (f, 0, bm, 1);
    bank.connect (m, 0, bm, 2);
    bank.connect (sc, 0, bm, 3);
    bank.connect (bm, 0, dr, 0);
    bank.connect (dr, 0, cr, 0);
    bank.connect (cr, 0, tp, 0);
    bank.connect (tp, 0, cho, 0);
    bank.connect (cho, 0, pha, 0);
    bank.connect (pha, 0, fla, 0);
    bank.connect (fla, 0, res, 0);
    bank.connect (res, 0, par, 0);
    bank.connect (par, 0, cmp, 0);
    bank.connect (cmp, 0, out2, 0);

    const float bankPeak = runPatch (engine, bank, 20, true);
    if (bankPeak < 1.0e-4f)
    {
        std::cout << "  [fail] ACNA module bank peak " << bankPeak << "\n";
        ok = false;
    }
    else
    {
        std::cout << "  [ok] ACNA module bank peak " << bankPeak << "\n";
    }

    // New ACNA utility/performance bank: input, freq, pluck, S&H, env follower, mult, hydra, quant
    Patch bank2;
    const int k2 = bank2.addNode (NodeType::key, 20, 20);
    const int plk = bank2.addNode (NodeType::pluck, 230, 20);
    const int frq = bank2.addNode (NodeType::freq, 470, 20);
    const int hyd = bank2.addNode (NodeType::hydra, 700, 20);
    const int o2 = bank2.addNode (NodeType::output, 940, 20);
    const int lfo2 = bank2.addNode (NodeType::lfo, 20, 280);
    const int sh = bank2.addNode (NodeType::samplehold, 230, 280);
    const int qnt = bank2.addNode (NodeType::quant, 470, 280);
    const int mul = bank2.addNode (NodeType::mult, 700, 280);
    const int eff = bank2.addNode (NodeType::envf, 230, 450);
    const int inp = bank2.addNode (NodeType::input, 20, 450);

    bank2.connect (k2, 0, plk, 0);
    bank2.connect (k2, 1, plk, 1);
    bank2.connect (plk, 0, frq, 0);
    bank2.connect (frq, 0, hyd, 0);
    bank2.connect (hyd, 0, o2, 0);
    bank2.connect (lfo2, 0, sh, 0);
    bank2.connect (k2, 1, sh, 1);
    bank2.connect (sh, 0, qnt, 0);
    bank2.connect (qnt, 0, mul, 0);
    bank2.connect (inp, 0, eff, 0);
    bank2.connect (eff, 0, mul, 0);

    const float bank2Peak = runPatch (engine, bank2, 20, true);
    if (bank2Peak < 1.0e-4f)
    {
        std::cout << "  [fail] utility bank peak " << bank2Peak << "\n";
        ok = false;
    }
    else
    {
        std::cout << "  [ok] utility bank peak " << bank2Peak << "\n";
    }

    // Sampler: write a short test WAV, load it into a SAMPLER node and render
    {
        auto temp = juce::File::getSpecialLocation (juce::File::tempDirectory)
                        .getChildFile ("acna_modular_sampler_test.wav");
        temp.deleteFile();
        {
            juce::AudioBuffer<float> src (1, 48000);
            for (int i = 0; i < src.getNumSamples(); ++i)
                src.setSample (0, i, std::sin (2.0f * juce::MathConstants<float>::pi
                                              * 220.0f * (float) i / 48000.0f) * 0.5f);
            juce::WavAudioFormat wav;
            if (auto stream = std::unique_ptr<juce::FileOutputStream> (temp.createOutputStream()))
            {
                if (auto* writer = wav.createWriterFor (stream.get(), 48000.0, 1, 16, {}, 0))
                {
                    stream.release();
                    writer->writeFromAudioSampleBuffer (src, 0, src.getNumSamples());
                    delete writer;
                }
            }
        }

        Patch sp;
        const int sk = sp.addNode (NodeType::key, 20, 20);
        const int sm = sp.addNode (NodeType::sampler, 250, 20);
        const int so = sp.addNode (NodeType::output, 520, 20);
        if (auto* n = sp.findNode (sm))
            n->samplePath = temp.getFullPathName();
        sp.connect (sk, 0, sm, 0);
        sp.connect (sk, 1, sm, 1);
        sp.connect (sm, 0, so, 0);
        const float samplePeak = runPatch (engine, sp, 20, true);
        if (samplePeak < 1.0e-4f)
        {
            std::cout << "  [fail] sampler peak " << samplePeak << "\n";
            ok = false;
        }
        else
        {
            std::cout << "  [ok] sampler peak " << samplePeak << "\n";
        }
        temp.deleteFile();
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
