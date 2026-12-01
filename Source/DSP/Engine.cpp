#include "DSP/Engine.h"
#include <juce_audio_formats/juce_audio_formats.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <vector>

namespace acna::modular
{
namespace
{

static inline float clamp01 (float v) { return juce::jlimit (0.0f, 1.0f, v); }
static inline float expMap (float v, float lo, float hi)
{
    return lo * std::pow (hi / lo, clamp01 (v));
}

static inline float polyBlep (double t, double dt)
{
    if (dt <= 0.0) return 0.0f;
    if (t < dt) { t /= dt; return (float) (t + t - t * t - 1.0); }
    if (t > 1.0 - dt) { t = (t - 1.0) / dt; return (float) (t * t + t + t + 1.0); }
    return 0.0f;
}

struct SVF
{
    float ic1 = 0.0f, ic2 = 0.0f;

    void reset() { ic1 = ic2 = 0.0f; }

    float process (float x, float cutoff, float resonance, double sr, int mode)
    {
        cutoff = juce::jlimit (20.0f, (float) (sr * 0.45), cutoff);
        const float g = std::tan (juce::MathConstants<float>::pi * cutoff / (float) sr);
        const float q = 0.5f + clamp01 (resonance) * 18.0f;
        const float k = 1.0f / q;
        const float a1 = 1.0f / (1.0f + g * (g + k));
        const float a2 = g * a1;
        const float a3 = g * a2;
        const float v3 = x - ic2;
        const float v1 = a1 * ic1 + a2 * v3;
        const float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.0f * v1 - ic1;
        ic2 = 2.0f * v2 - ic2;

        if (mode == 1) return x - k * v1 - v2;
        if (mode == 2) return v1;
        return v2;
    }
};

struct NodeState
{
    int type = -1;
    double phase = 0.0, phase2 = 0.0, phase3 = 0.0;
    float lastFm = 0.0f;
    bool gatePrev = false;
    float lp = 0.0f;
    juce::ADSR env;
    SVF filter;

    std::vector<float> bufL, bufR;
    int write = 0;

    std::vector<float> revL[4], revR[4];
    int revIdx[4] {};
    float revLpL[4] {}, revLpR[4] {};

    std::vector<float> resL[3], resR[3];
    int resIdx[3] {};
    float resLpL[3] {}, resLpR[3] {};

    float lp2 = 0.0f;
    float wowPhase = 0.0f;
    float envLp = 0.0f;
    float held = 0.0f;
    float apL[4] {}, apR[4] {};
    SVF hydra[3];

    struct Grain
    {
        bool active = false;
        double pos = 0.0, inc = 1.0;
        int age = 0, length = 0;
        float pan = 0.0f;
    };
    Grain grains[6];
    double spawnClock = 0.0;

    std::vector<float> sampleData;
    double sampleRate = 44100.0;
    double samplePos = 0.0;
    bool samplePlaying = false;
    juce::String samplePath;

    void configure (int newType, double sr)
    {
        if (type == newType) return;

        type = newType;
        phase = phase2 = phase3 = 0.0;
        lastFm = 0.0f;
        gatePrev = false;
        lp = 0.0f;
        filter.reset();
        env.reset();
        env.setSampleRate (sr);

        bufL.clear();
        bufR.clear();
        write = 0;
        for (int i = 0; i < 4; ++i)
        {
            revL[i].clear();
            revR[i].clear();
            revIdx[i] = 0;
            revLpL[i] = revLpR[i] = 0.0f;
        }

        for (int i = 0; i < 3; ++i)
        {
            resL[i].clear();
            resR[i].clear();
            resIdx[i] = 0;
            resLpL[i] = resLpR[i] = 0.0f;
        }

        lp2 = 0.0f;
        wowPhase = 0.0f;
        envLp = 0.0f;
        held = 0.0f;
        for (int i = 0; i < 3; ++i) hydra[i].reset();
        for (int i = 0; i < 4; ++i) { apL[i] = apR[i] = 0.0f; }
        for (auto& g : grains) g = {};
        spawnClock = 0.0;

        if (newType == (int) NodeType::delay || newType == (int) NodeType::particle)
        {
            const int n = juce::jmax (1024, (int) (sr * 1.6));
            bufL.assign ((size_t) n, 0.0f);
            bufR.assign ((size_t) n, 0.0f);
        }
        else if (newType == (int) NodeType::chorus || newType == (int) NodeType::flanger)
        {
            const int n = juce::jmax (512, (int) (sr * 0.10));
            bufL.assign ((size_t) n, 0.0f);
            bufR.assign ((size_t) n, 0.0f);
        }
        else if (newType == (int) NodeType::reverb)
        {
            const int n = juce::jmax (256, (int) (sr * 0.12));
            for (int i = 0; i < 4; ++i)
            {
                revL[i].assign ((size_t) n, 0.0f);
                revR[i].assign ((size_t) n, 0.0f);
            }
        }
        else if (newType == (int) NodeType::resonator)
        {
            const int n = juce::jmax (128, (int) (sr * 0.06));
            for (int i = 0; i < 3; ++i)
            {
                resL[i].assign ((size_t) n, 0.0f);
                resR[i].assign ((size_t) n, 0.0f);
            }
        }
        else if (newType == (int) NodeType::pluck)
        {
            const int n = juce::jmax (256, (int) (sr * 0.06));
            bufL.assign ((size_t) n, 0.0f);
            bufR.assign ((size_t) n, 0.0f);
        }
    }

    void loadSample (const juce::String& path, double hostRate)
    {
        juce::ignoreUnused (hostRate);
        if (path == samplePath)
            return;

        samplePath = path;
        sampleData.clear();
        samplePos = 0.0;
        samplePlaying = false;

        if (path.isEmpty())
            return;

        juce::AudioFormatManager formats;
        formats.registerBasicFormats();
        auto file = juce::File (path);
        if (! file.existsAsFile())
            return;

        if (auto reader = std::unique_ptr<juce::AudioFormatReader> (formats.createReaderFor (file)))
        {
            const int n = (int) reader->lengthInSamples;
            if (n <= 0)
                return;

            juce::AudioBuffer<float> buffer ((int) juce::jmax (1u, reader->numChannels), n);
            reader->read (&buffer, 0, n, 0, true, true);
            sampleData.resize ((size_t) n);
            for (int i = 0; i < n; ++i)
            {
                float v = 0.0f;
                for (int c = 0; c < buffer.getNumChannels(); ++c)
                    v += buffer.getSample (c, i);
                sampleData[(size_t) i] = v / (float) buffer.getNumChannels();
            }
            sampleRate = reader->sampleRate;
        }
    }

    void reset()
    {
        phase = phase2 = phase3 = 0.0;
        lastFm = 0.0f;
        gatePrev = false;
        lp = 0.0f;
        filter.reset();
        env.reset();
        std::fill (bufL.begin(), bufL.end(), 0.0f);
        std::fill (bufR.begin(), bufR.end(), 0.0f);
        write = 0;
        for (int i = 0; i < 4; ++i)
        {
            std::fill (revL[i].begin(), revL[i].end(), 0.0f);
            std::fill (revR[i].begin(), revR[i].end(), 0.0f);
            revIdx[i] = 0;
            revLpL[i] = revLpR[i] = 0.0f;
            apL[i] = apR[i] = 0.0f;
            samplePos = 0.0;
        samplePlaying = false;
        }
        for (int i = 0; i < 3; ++i)
        {
            std::fill (resL[i].begin(), resL[i].end(), 0.0f);
            std::fill (resR[i].begin(), resR[i].end(), 0.0f);
            resIdx[i] = 0;
            resLpL[i] = resLpR[i] = 0.0f;
        }
        lp2 = 0.0f;
        wowPhase = 0.0f;
        envLp = 0.0f;
        held = 0.0f;
        for (int i = 0; i < 3; ++i) hydra[i].reset();
        for (auto& g : grains) g = {};
        spawnClock = 0.0;
        samplePos = 0.0;
        samplePlaying = false;
    }
};

static float readDelay (const std::vector<float>& b, int write, double delay)
{
    if (b.empty()) return 0.0f;
    const double size = (double) b.size();
    double p = (double) write - delay;
    while (p < 0.0) p += size;
    const int i0 = (int) p % (int) size;
    const int i1 = (i0 + 1) % (int) size;
    const float f = (float) (p - std::floor (p));
    return b[(size_t) i0] * (1.0f - f) + b[(size_t) i1] * f;
}

static float comb (std::vector<float>& b, int& idx, int delay, float fb, float damp, float& lp, float x)
{
    if (b.empty()) return 0.0f;
    delay = juce::jlimit (1, (int) b.size() - 1, delay);
    const float y = b[(size_t) ((idx - delay + (int) b.size()) % (int) b.size())];
    lp += (y - lp) * damp;
    b[(size_t) idx] = x + lp * fb;
    idx = (idx + 1) % (int) b.size();
    return y;
}

} // namespace

//==============================================================================
struct Engine::Impl
{
    double sr = 44100.0;
    NodeState states[128];
    std::atomic<std::shared_ptr<const Patch>> patch;
    std::atomic<float> peakL { 0.0f }, peakR { 0.0f };
    juce::SpinLock stateLock;
    float externalSample = 0.0f;

    std::vector<int> held;
    int currentNote = 60;
    double glideNote = 60.0;
    bool gate = false;
    float velocity = 0.0f;

    void configurePatch (const Patch& p)
    {
        for (const auto& n : p.nodes)
        {
            if (n.id >= 0 && n.id < 128)
            {
                states[n.id].configure ((int) n.type, sr);
                if (n.type == NodeType::sampler)
                    states[n.id].loadSample (n.samplePath, sr);
            }
        }
    }

    void setPatch (std::shared_ptr<const Patch> p)
    {
        const juce::SpinLock::ScopedLockType lock (stateLock);
        if (p != nullptr)
            configurePatch (*p);
        patch.store (std::move (p));
    }

    void prepare (double sampleRate)
    {
        sr = juce::jmax (8000.0, sampleRate);
        auto p = patch.load();
        if (p != nullptr)
            configurePatch (*p);
        reset();
    }

    void reset()
    {
        const juce::SpinLock::ScopedLockType lock (stateLock);
        for (auto& s : states) s.reset();
        held.clear();
        gate = false;
        currentNote = 60;
        glideNote = 60.0;
        velocity = 0.0f;
        peakL.store (0.0f);
        peakR.store (0.0f);
    }

    void noteOn (int note, float vel)
    {
        held.erase (std::remove (held.begin(), held.end(), note), held.end());
        held.push_back (note);
        currentNote = note;
        glideNote = note;
        velocity = juce::jlimit (0.0f, 1.0f, vel);
        gate = true;
    }

    void noteOff (int note)
    {
        held.erase (std::remove (held.begin(), held.end(), note), held.end());
        if (held.empty())
        {
            gate = false;
        }
        else
        {
            currentNote = held.back();
            gate = true;
        }
    }

    void allNotesOff()
    {
        held.clear();
        gate = false;
    }

    void processNode (const PatchNode& n, NodeState& s, const float* in, float* out,
                      float& mixL, float& mixR)
    {
        out[0] = out[1] = out[2] = out[3] = 0.0f;
        const auto& p = n.params;

        switch (n.type)
        {
            case NodeType::key:
                out[0] = (float) ((glideNote - 60.0) / 12.0);
                out[1] = gate ? 1.0f : 0.0f;
                out[2] = velocity;
                break;

            case NodeType::vco:
            {
                const float tune = (p[1] - 0.5f) * 48.0f;
                const float fine = (p[2] - 0.5f) * 2.0f;
                const double freq = 261.625565 * std::pow (2.0, (in[0] + tune / 12.0 + fine / 1200.0));
                const double dt = juce::jlimit (0.0, 0.49, freq / sr + std::abs (in[1]) * 0.10);
                s.phase += dt;
                if (s.phase >= 1.0) s.phase -= 1.0;

                const int wave = juce::jlimit (0, 3, (int) std::floor (p[0] * 4.0f));
                float v = 0.0f;
                if (wave == 0)
                    v = (float) std::sin (s.phase * juce::MathConstants<double>::twoPi);
                else if (wave == 1)
                    v = (float) (2.0 * s.phase - 1.0) - polyBlep (s.phase, dt);
                else if (wave == 2)
                    v = (s.phase < 0.5 ? 1.0f : -1.0f) + polyBlep (s.phase, dt)
                        - polyBlep (std::fmod (s.phase + 0.5, 1.0), dt);
                else
                    v = (float) (1.0 - 4.0 * std::abs (s.phase - 0.5));

                out[0] = v * p[3];
                break;
            }

            case NodeType::noise:
                s.lp += ((juce::Random::getSystemRandom().nextFloat() * 2.0f - 1.0f) - s.lp)
                        * (0.02f + p[0] * 0.35f);
                out[0] = s.lp * 0.7f;
                break;

            case NodeType::vcf:
            {
                const int mode = juce::jlimit (0, 2, (int) std::floor (p[0] * 3.0f));
                const float base = expMap (p[1], 30.0f, 18000.0f);
                const float cutoff = base * std::pow (2.0f, in[1] * 4.0f);
                const float res = clamp01 (p[2] + in[2]);
                const float drive = 1.0f + p[3] * 8.0f;
                out[0] = s.filter.process (std::tanh (in[0] * drive), cutoff, res, sr,
                                           mode == 0 ? 0 : (mode == 1 ? 1 : 2));
                break;
            }

            case NodeType::vca:
            {
                const float cv = clamp01 (in[1]);
                const float amt = clamp01 (p[1]);
                const float gain = p[0] * ((1.0f - amt) + amt * cv);
                out[0] = in[0] * gain;
                break;
            }

            case NodeType::adsr:
            {
                const bool gateNow = in[0] > 0.5f;
                if (gateNow && ! s.gatePrev) s.env.noteOn();
                if (! gateNow && s.gatePrev) s.env.noteOff();
                s.gatePrev = gateNow;
                s.env.setParameters ({ expMap (p[0], 0.001f, 5.0f),
                                       expMap (p[1], 0.001f, 5.0f),
                                       clamp01 (p[2]),
                                       expMap (p[3], 0.001f, 8.0f) });
                out[0] = s.env.getNextSample();
                break;
            }

            case NodeType::lfo:
            {
                const float rate = expMap (p[0], 0.02f, 30.0f);
                s.phase += rate / sr;
                if (s.phase >= 1.0) s.phase -= 1.0;
                const int shape = juce::jlimit (0, 4, (int) std::floor (p[1] * 5.0f));
                float v;
                switch (shape)
                {
                    case 1:  v = (float) (4.0 * std::abs (s.phase - 0.5) - 1.0); break;
                    case 2:  v = (float) (2.0 * s.phase - 1.0); break;
                    case 3:  v = s.phase < 0.5 ? 1.0f : -1.0f; break;
                    case 4:  v = std::sin ((float) s.phase * 917.0f) > 0.0f ? 1.0f : -1.0f; break;
                    default: v = (float) std::sin (s.phase * juce::MathConstants<double>::twoPi); break;
                }
                out[0] = v * p[2];
                break;
            }

            case NodeType::att:
                out[0] = in[0] * (p[0] * 2.0f - 1.0f) + (p[1] * 2.0f - 1.0f);
                break;

            case NodeType::mix4:
                out[0] = (in[0] * p[0] + in[1] * p[1] + in[2] * p[2] + in[3] * p[3]) * 0.45f;
                break;

            case NodeType::delay:
            {
                const double time = 0.03 + p[0] * 1.20;
                const float fb = juce::jlimit (0.0f, 0.92f, p[1] * 0.92f);
                const float mix = clamp01 (p[2]);
                const float wet = readDelay (s.bufL, s.write, time * sr);
                s.bufL[(size_t) s.write] = in[0] + wet * fb;
                s.write = (s.write + 1) % (int) s.bufL.size();
                out[0] = in[0] * (1.0f - mix) + wet * mix;
                break;
            }

            case NodeType::reverb:
            {
                const float size = 0.35f + p[0] * 0.90f;
                const float fb = 0.35f + p[1] * 0.50f;
                const float damp = 0.15f + p[1] * 0.70f;
                const float mix = clamp01 (p[2]);
                static const float base[4] = { 0.0297f, 0.0371f, 0.0411f, 0.0437f };
                float wet = 0.0f;
                for (int i = 0; i < 4; ++i)
                {
                    const int d = (int) (base[i] * size * (float) sr);
                    wet += comb (s.revL[i], s.revIdx[i], d, fb, damp, s.revLpL[i], in[0]);
                }
                wet *= 0.25f;
                out[0] = in[0] * (1.0f - mix) + wet * mix;
                break;
            }

            case NodeType::abyss:
            {
                const double freq = 261.625565 * std::pow (2.0, in[0] + in[1] * 0.05);
                const double dt = juce::jlimit (0.0, 0.49, freq / sr);
                s.phase += dt; if (s.phase >= 1.0) s.phase -= 1.0;
                s.phase2 += dt * 0.5; if (s.phase2 >= 1.0) s.phase2 -= 1.0;

                const float saw = (float) (2.0 * s.phase - 1.0) - polyBlep (s.phase, dt);
                const float square = (s.phase < 0.5 ? 1.0f : -1.0f) + polyBlep (s.phase, dt)
                    - polyBlep (std::fmod (s.phase + 0.5, 1.0), dt);
                const float sine = (float) std::sin (s.phase * juce::MathConstants<double>::twoPi);
                const float sub = (float) (2.0 * s.phase2 - 1.0) - polyBlep (s.phase2, dt * 0.5);
                const float noise = juce::Random::getSystemRandom().nextFloat() * 2.0f - 1.0f;

                float base = p[0] < 0.5f ? sine + (saw - sine) * (p[0] * 2.0f)
                                         : saw + (square - saw) * ((p[0] - 0.5f) * 2.0f);
                out[0] = (base * (1.0f - 0.3f * p[1]) + sub * 0.4f * p[1]
                          + noise * 0.12f * p[2]) * p[3];
                break;
            }

            case NodeType::fracture:
            {
                const double freq = 261.625565 * std::pow (2.0, in[0]);
                const double dt = juce::jlimit (0.0, 0.49, freq / sr);
                s.phase += dt; if (s.phase >= 1.0) s.phase -= 1.0;
                s.phase2 += dt * (0.5 + p[1] * 7.5); if (s.phase2 >= 1.0) s.phase2 -= 1.0;

                const float fm = (float) std::sin (s.phase2 * juce::MathConstants<double>::twoPi
                                                   + s.lastFm * p[2] * 5.0f);
                s.lastFm = fm;
                out[0] = (float) std::sin (s.phase * juce::MathConstants<double>::twoPi
                                           + p[0] * 7.0f * fm) * p[3];
                break;
            }

            case NodeType::mutant:
            {
                const double freq = 261.625565 * std::pow (2.0, in[0]);
                const double detune = p[0] * 0.6;
                const double f2 = freq * std::pow (2.0, detune / 12.0);
                const double f3 = freq * std::pow (2.0, -detune / 12.0);
                const double d1 = juce::jlimit (0.0, 0.49, freq / sr);
                const double d2 = juce::jlimit (0.0, 0.49, f2 / sr);
                const double d3 = juce::jlimit (0.0, 0.49, f3 / sr);
                s.phase += d1; if (s.phase >= 1.0) s.phase -= 1.0;
                s.phase2 += d2; if (s.phase2 >= 1.0) s.phase2 -= 1.0;
                s.phase3 += d3; if (s.phase3 >= 1.0) s.phase3 -= 1.0;

                const float s1 = (float) (2.0 * s.phase - 1.0) - polyBlep (s.phase, d1);
                const float s2 = (float) (2.0 * s.phase2 - 1.0) - polyBlep (s.phase2, d2);
                const float s3 = (float) (2.0 * s.phase3 - 1.0) - polyBlep (s.phase3, d3);
                float v = (s1 + s2 + s3) * 0.33f;
                v = v * (1.0f - 0.4f * p[1]) + s1 * 0.5f * p[1];
                s.lp2 += (v - s.lp2) * (0.04f + p[2] * 0.4f);
                out[0] = s.lp2 * p[3];
                break;
            }

            case NodeType::subcore:
            {
                const double octave = (p[0] * 2.0f - 1.0f) * 2.0f;
                const double freq = 261.625565 * std::pow (2.0, in[0] + octave);
                const double dt = juce::jlimit (0.0, 0.49, freq / sr);
                s.phase += dt; if (s.phase >= 1.0) s.phase -= 1.0;
                const int wave = juce::jlimit (0, 2, (int) std::floor (p[1] * 3.0f));
                float v = wave == 0 ? (float) std::sin (s.phase * juce::MathConstants<double>::twoPi)
                        : wave == 1 ? (float) (1.0 - 4.0 * std::abs (s.phase - 0.5))
                        : (s.phase < 0.5 ? 1.0f : -1.0f);
                out[0] = v * p[2];
                break;
            }

            case NodeType::drive:
            {
                const float dry = in[0];
                const float x = std::tanh (in[0] * (1.0f + p[0] * 14.0f));
                s.lp2 += (x - s.lp2) * (0.02f + p[1] * 0.55f);
                out[0] = dry * (1.0f - p[2]) + s.lp2 * p[2];
                break;
            }

            case NodeType::crush:
            {
                const float bits = juce::jmax (2.0f, 16.0f - p[0] * 14.0f);
                const float step = std::pow (2.0f, -bits);
                s.spawnClock += p[1] * 0.95;
                if (s.spawnClock >= 1.0)
                {
                    s.spawnClock -= 1.0;
                    s.wowPhase = step * std::floor (in[0] / step);
                }
                out[0] = in[0] * (1.0f - p[2]) + s.wowPhase * p[2];
                break;
            }

            case NodeType::tape:
            {
                s.wowPhase += 0.7f / (float) sr;
                const float x = std::tanh (in[0] * (1.0f + p[0] * 10.0f));
                s.lp2 += (x - s.lp2) * (0.03f + p[1] * 0.5f);
                const float wow = 1.0f + p[2] * 0.03f
                    * (float) std::sin (s.wowPhase * juce::MathConstants<double>::twoPi);
                out[0] = in[0] * (1.0f - p[3]) + s.lp2 * wow * p[3];
                break;
            }

            case NodeType::chorus:
            {
                const float rate = expMap (p[0], 0.05f, 8.0f);
                s.phase += rate / sr; if (s.phase >= 1.0) s.phase -= 1.0;
                const float lfo = (float) std::sin (s.phase * juce::MathConstants<double>::twoPi);
                const double delay = (0.012 + 0.008 * p[1] * lfo) * sr;
                const float wet = readDelay (s.bufL, s.write, delay);
                if (! s.bufL.empty()) s.bufL[(size_t) s.write] = in[0];
                if (! s.bufR.empty()) s.bufR[(size_t) s.write] = in[0];
                if (! s.bufL.empty()) s.write = (s.write + 1) % (int) s.bufL.size();
                out[0] = in[0] * (1.0f - p[2]) + wet * p[2];
                break;
            }

            case NodeType::phaser:
            {
                const float rate = expMap (p[0], 0.05f, 8.0f);
                s.phase += rate / sr; if (s.phase >= 1.0) s.phase -= 1.0;
                const float lfo = (float) std::sin (s.phase * juce::MathConstants<double>::twoPi);
                const float coeff = 0.2f + 0.6f * p[1] * (0.5f + 0.5f * lfo);
                float x = in[0] + s.lastFm * p[2] * 0.7f;
                for (int i = 0; i < 4; ++i)
                {
                    const float y = -coeff * x + s.apL[i];
                    s.apL[i] = x + coeff * y;
                    x = y;
                }
                s.lastFm = x;
                out[0] = in[0] * (1.0f - p[3]) + x * p[3];
                break;
            }

            case NodeType::flanger:
            {
                const float rate = expMap (p[0], 0.05f, 8.0f);
                s.phase += rate / sr; if (s.phase >= 1.0) s.phase -= 1.0;
                const float lfo = (float) std::sin (s.phase * juce::MathConstants<double>::twoPi);
                const double delay = (0.0015 + 0.004 * p[1] * (0.5f + 0.5f * lfo)) * sr;
                const float wet = readDelay (s.bufL, s.write, delay);
                if (! s.bufL.empty()) s.bufL[(size_t) s.write] = in[0] + wet * p[2] * 0.9f;
                if (! s.bufR.empty()) s.bufR[(size_t) s.write] = in[0] + wet * p[2] * 0.9f;
                if (! s.bufL.empty()) s.write = (s.write + 1) % (int) s.bufL.size();
                out[0] = in[0] * (1.0f - p[3]) + wet * p[3];
                break;
            }

            case NodeType::resonator:
            {
                const float tune = 0.5f + p[0] * 1.5f;
                const float fb = 0.45f + p[1] * 0.5f;
                static const float roots[3] = { 110.0f, 164.81f, 220.0f };
                float wet = 0.0f;
                for (int i = 0; i < 3; ++i)
                {
                    const int d = (int) (sr / (roots[i] * tune));
                    wet += comb (s.resL[i], s.resIdx[i], d, fb, 0.6f, s.resLpL[i], in[0]);
                }
                wet *= 0.33f;
                out[0] = in[0] * (1.0f - p[2]) + wet * p[2];
                break;
            }

            case NodeType::particle:
            {
                if (s.bufL.empty()) break;
                const int size = (int) s.bufL.size();
                s.bufL[(size_t) s.write] = in[0];
                s.bufR[(size_t) s.write] = in[0];
                s.write = (s.write + 1) % size;

                const float rate = 1.0f + p[0] * 30.0f;
                const double pitch = std::pow (2.0, (p[2] * 2.0f - 1.0f));
                s.spawnClock -= 1.0 / sr;
                if (s.spawnClock <= 0.0)
                {
                    s.spawnClock = 1.0 / rate;
                    for (auto& g : s.grains)
                    {
                        if (g.active) continue;
                        g.active = true;
                        g.pos = juce::Random::getSystemRandom().nextDouble() * (double) size;
                        g.inc = pitch;
                        g.age = 0;
                        g.length = (int) ((0.03 + 0.16 * p[1]) * sr);
                        break;
                    }
                }

                float wet = 0.0f;
                for (auto& g : s.grains)
                {
                    if (! g.active) continue;
                    const int i0 = (int) g.pos % size;
                    const float w = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi
                        * (float) g.age / (float) juce::jmax (1, g.length));
                    wet += s.bufL[(size_t) i0] * w;
                    g.pos += g.inc;
                    if (g.pos >= (double) size) g.pos -= (double) size;
                    if (++g.age >= g.length) g.active = false;
                }
                wet *= 0.25f;
                out[0] = in[0] * (1.0f - p[3]) + wet * p[3];
                break;
            }

            case NodeType::comp:
            {
                const float threshold = -60.0f + p[0] * 60.0f;
                const float envDb = juce::Decibels::gainToDecibels (juce::jmax (1.0e-5f, std::abs (in[0])));
                const float over = juce::jmax (0.0f, envDb - threshold);
                const float ratio = 1.0f + p[1] * 19.0f;
                const float reduce = over * (1.0f - 1.0f / ratio);
                const float makeup = p[2] * 24.0f - 12.0f;
                out[0] = in[0] * juce::Decibels::decibelsToGain (-reduce + makeup);
                break;
            }

            case NodeType::input:
                out[0] = externalSample;
                break;

            case NodeType::freq:
            {
                const float hz = (p[0] * 2.0f - 1.0f) * 2000.0f;
                s.phase += hz / sr; if (s.phase >= 1.0) s.phase -= 1.0;
                const float ring = in[0] * (float) std::sin (s.phase * juce::MathConstants<double>::twoPi);
                out[0] = in[0] * (1.0f - p[1]) + ring * p[1];
                break;
            }

            case NodeType::pluck:
            {
                if (s.bufL.empty()) break;
                const bool gateNow = in[1] > 0.5f;
                if (gateNow && ! s.gatePrev)
                    for (auto& v : s.bufL) v = juce::Random::getSystemRandom().nextFloat() * 1.6f - 0.8f;
                s.gatePrev = gateNow;

                const double freq = 261.625565 * std::pow (2.0, in[0]);
                const int delay = juce::jlimit (2, (int) s.bufL.size() - 1, (int) (sr / juce::jmax (30.0, freq)));
                const float read = readDelay (s.bufL, s.write, (double) delay);
                s.lp += (read - s.lp) * (0.05f + p[1] * 0.85f);
                s.bufL[(size_t) s.write] = s.lp * p[0];
                s.write = (s.write + 1) % (int) s.bufL.size();
                out[0] = read * p[2];
                break;
            }

            case NodeType::samplehold:
            {
                const bool trig = in[1] > 0.5f;
                if (trig && ! s.gatePrev) s.held = in[0];
                s.gatePrev = trig;
                s.lp += (s.held - s.lp) * (0.005f + p[0] * 0.35f);
                out[0] = s.lp;
                break;
            }

            case NodeType::envf:
            {
                const float rectified = std::abs (in[0]);
                const float attack = 0.005f + p[0] * 0.45f;
                const float release = 0.005f + p[1] * 0.95f;
                s.envLp += (rectified - s.envLp) * (rectified > s.envLp ? attack : release);
                out[0] = s.envLp * p[2];
                break;
            }

            case NodeType::mult:
                out[0] = out[1] = out[2] = in[0];
                break;

            case NodeType::hydra:
            {
                static const float bands[3] = { 200.0f, 1000.0f, 5000.0f };
                float wet = 0.0f;
                for (int i = 0; i < 3; ++i)
                    wet += s.hydra[i].process (in[0], bands[i], 0.55f, sr, 2) * p[i];
                wet *= 0.7f;
                out[0] = in[0] * (1.0f - p[3]) + wet * p[3];
                break;
            }

            case NodeType::quant:
            {
                const int scale = juce::jlimit (0, 3, (int) std::floor (p[0] * 4.0f));
                const int root = (int) std::round (p[1] * 11.0f);
                static const int major[7] = { 0, 2, 4, 5, 7, 9, 11 };
                static const int minor[7] = { 0, 2, 3, 5, 7, 8, 10 };
                static const int penta[5] = { 0, 2, 4, 7, 9 };
                auto allowed = [scale] (int s)
                {
                    if (scale == 0) return true;
                    if (scale == 3) return std::find (std::begin (penta), std::end (penta), s) != std::end (penta);
                    const int* set = scale == 1 ? major : minor;
                    return std::find (set, set + 7, s) != set + 7;
                };
                int semis = (int) std::round (in[0] * 12.0f);
                int best = semis;
                for (int d = 0; d < 6; ++d)
                {
                    if (allowed (((semis - d) % 12 + 12) % 12)) { best = semis - d; break; }
                    if (allowed (((semis + d) % 12 + 12) % 12)) { best = semis + d; break; }
                }
                out[0] = (best + root) / 12.0f;
                break;
            }

            case NodeType::sampler:
            {
                if (s.sampleData.empty()) break;
                const bool gateNow = in[1] > 0.5f;
                if (gateNow && ! s.gatePrev)
                {
                    s.samplePos = (double) p[0] * (double) (s.sampleData.size() - 1);
                    s.samplePlaying = true;
                }
                s.gatePrev = gateNow;
                if (! s.samplePlaying) break;

                const double length = (double) s.sampleData.size();
                const double start = juce::jlimit (0.0, length - 2.0, (double) p[0] * (length - 1.0));
                const double end = juce::jlimit (start + 1.0, length - 1.0,
                                                 (double) p[1] * (length - 1.0));
                const double pitch = (p[2] * 2.0f - 1.0f) * 12.0;
                const double rate = std::pow (2.0, (in[0] + pitch) / 12.0)
                                    * (s.sampleRate / sr);
                s.samplePos += rate;

                if (p[3] > 0.5f)
                {
                    if (s.samplePos >= end)
                        s.samplePos = start + std::fmod (s.samplePos - start, end - start);
                }
                else if (s.samplePos >= end)
                {
                    s.samplePlaying = false;
                    break;
                }

                const int i0 = (int) s.samplePos;
                const int i1 = juce::jlimit (0, (int) s.sampleData.size() - 1, i0 + 1);
                const float f = (float) (s.samplePos - std::floor (s.samplePos));
                out[0] = (s.sampleData[(size_t) i0] * (1.0f - f)
                          + s.sampleData[(size_t) i1] * f) * 0.8f;
                break;
            }

            case NodeType::output:
            {
                const float pan = juce::jlimit (-1.0f, 1.0f, p[1] * 2.0f - 1.0f);
                const float gl = std::cos ((pan + 1.0f) * juce::MathConstants<float>::pi * 0.25f);
                const float gr = std::sin ((pan + 1.0f) * juce::MathConstants<float>::pi * 0.25f);
                mixL += in[0] * p[0] * gl;
                mixR += in[0] * p[0] * gr;
                break;
            }
        }
    }

    void process (juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midi,
                  const float* externalInput)
    {
        const juce::SpinLock::ScopedLockType lock (stateLock);
        const int numSamples = buffer.getNumSamples();
        auto* outL = buffer.getWritePointer (0);
        auto* outR = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : outL;

        auto p = patch.load();
        if (p == nullptr || p->nodes.empty())
        {
            buffer.clear();
            peakL.store (0.0f);
            peakR.store (0.0f);
            return;
        }

        struct Event { int pos; juce::MidiMessage msg; };
        std::vector<Event> events;
        for (const auto metadata : midi)
            events.push_back ({ metadata.samplePosition, metadata.getMessage() });
        size_t evIndex = 0;

        std::vector<int> order = p->order();
        if (order.empty())
            for (const auto& n : p->nodes)
                order.push_back (n.id);

        const PatchNode* keyNode = nullptr;
        for (const auto& n : p->nodes)
            if (n.type == NodeType::key) { keyNode = &n; break; }

        float localPeakL = 0.0f, localPeakR = 0.0f;

        for (int i = 0; i < numSamples; ++i)
        {
            externalSample = externalInput != nullptr ? externalInput[i] : 0.0f;
            while (evIndex < events.size() && events[evIndex].pos <= i)
            {
                const auto msg = events[evIndex].msg;
                if (msg.isNoteOn()) noteOn (msg.getNoteNumber(), msg.getFloatVelocity());
                else if (msg.isNoteOff()) noteOff (msg.getNoteNumber());
                ++evIndex;
            }

            if (keyNode != nullptr)
            {
                const float glideTime = keyNode->params[0] * 0.5f;
                const double coef = glideTime > 0.0001f
                    ? 1.0 - std::exp (-1.0 / (glideTime * sr)) : 1.0;
                glideNote += ((double) currentNote - glideNote) * coef;
            }

            std::array<std::array<float, 4>, 128> outs {};
            float mixL = 0.0f, mixR = 0.0f;

            for (int id : order)
            {
                const auto* n = p->findNode (id);
                if (n == nullptr || id < 0 || id >= 128) continue;

                float in[4] { 0.0f, 0.0f, 0.0f, 0.0f };
                for (const auto& c : p->connections)
                    if (c.to == id && c.toPort >= 0 && c.toPort < 4)
                        in[c.toPort] += outs[(size_t) juce::jlimit (0, 127, c.from)][(size_t) juce::jlimit (0, 3, c.fromPort)];

                processNode (*n, states[id], in, outs[(size_t) id].data(), mixL, mixR);
            }

            outL[i] = mixL;
            if (outR != outL) outR[i] = mixR;
            localPeakL = juce::jmax (localPeakL, std::abs (mixL));
            localPeakR = juce::jmax (localPeakR, std::abs (mixR));
        }

        peakL.store (localPeakL);
        peakR.store (localPeakR);
    }
};

//==============================================================================
Engine::Engine() : impl (std::make_unique<Impl>()) {}
Engine::~Engine() = default;

void Engine::prepare (double sampleRate, int) { impl->prepare (sampleRate); }
void Engine::reset() { impl->reset(); }
void Engine::setPatch (std::shared_ptr<const Patch> p) { impl->setPatch (std::move (p)); }
std::shared_ptr<const Patch> Engine::getPatch() const { return impl->patch.load(); }
void Engine::noteOn (int note, float velocity) { impl->noteOn (note, velocity); }
void Engine::noteOff (int note) { impl->noteOff (note); }
void Engine::allNotesOff() { impl->allNotesOff(); }

void Engine::process (juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midi, double,
                      const float* externalInput)
{
    if (buffer.getNumChannels() > 0)
        impl->process (buffer, midi, externalInput);
}

float Engine::peakLeft() const { return impl->peakL.load(); }
float Engine::peakRight() const { return impl->peakR.load(); }

} // namespace acna::modular
