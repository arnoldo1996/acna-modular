#include "DSP/Engine.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <iterator>
#include <vector>

namespace acna::modular
{
namespace
{

//==============================================================================
static inline float clamp01 (float v) { return juce::jlimit (0.0f, 1.0f, v); }
static inline float softClip (float v) { return std::tanh (v); }

static inline float polyBlep (double t, double dt)
{
    if (dt <= 0.0)
        return 0.0f;

    if (t < dt)
    {
        t /= dt;
        return (float) (t + t - t * t - 1.0);
    }

    if (t > 1.0 - dt)
    {
        t = (t - 1.0) / dt;
        return (float) (t * t + t + t + 1.0);
    }

    return 0.0f;
}

//==============================================================================
struct SVF
{
    float ic1 = 0.0f, ic2 = 0.0f;

    void reset() { ic1 = ic2 = 0.0f; }

    float process (float x, float cutoff, float resonance, double sr, int mode)
    {
        cutoff = juce::jlimit (20.0f, (float) (sr * 0.45), cutoff);
        const float g = std::tan (juce::MathConstants<float>::pi * cutoff / (float) sr);
        const float q = 0.5f + clamp01 (resonance) * 15.0f;
        const float k = 1.0f / q;
        const float a1 = 1.0f / (1.0f + g * (g + k));
        const float a2 = g * a1;
        const float a3 = g * a2;

        const float v3 = x - ic2;
        const float v1 = a1 * ic1 + a2 * v3;
        const float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.0f * v1 - ic1;
        ic2 = 2.0f * v2 - ic2;

        switch (mode)
        {
            case 2:  return x - k * v1 - v2;   // HP
            case 3:  return x - k * v1 - v2;   // HP
            case 4:  return v1;                // BP
            default: return v2;                // LP
        }
    }
};

//==============================================================================
struct Shaper
{
    float lp = 0.0f;
    float held = 0.0f;
    float counter = 0.0f;

    void reset() { lp = held = counter = 0.0f; }

    float process (float x, int type, float amount, float tone, float bias,
                   float mix, double sr)
    {
        const float b = (bias - 0.5f) * 2.0f;
        float wet = x;

        switch (type)
        {
            case 1: // FOLD
                wet = std::sin ((x + b) * (1.0f + clamp01 (amount) * 10.0f));
                break;

            case 2: // CRUSH
            {
                const float a = clamp01 (amount);
                if (a > 0.001f)
                {
                    counter += a * 0.92f;
                    if (counter >= 1.0f)
                    {
                        counter -= 1.0f;
                        const float bits = juce::jmax (2.0f, 16.0f - a * 14.0f);
                        const float step = std::pow (2.0f, -bits);
                        held = step * std::floor ((x + b) / step);
                    }
                    wet = held;
                }
                break;
            }

            case 3: // TAPE
                wet = softClip ((x + b) * (1.0f + clamp01 (amount) * 10.0f));
                break;

            default:
                wet = x;
                break;
        }

        const float cutoff = 180.0f + clamp01 (tone) * 14000.0f;
        const float a = 1.0f - std::exp (-2.0f * juce::MathConstants<float>::pi
                                         * cutoff / (float) sr);
        lp += (wet - lp) * a;
        wet = lp;

        return x * (1.0f - clamp01 (mix)) + wet * clamp01 (mix);
    }
};

//==============================================================================
struct LFO
{
    double phase = 0.0;
    double inc = 0.0;
    float value = 0.0f;
    float randomValue = 0.0f;
    juce::Random rng;

    void setRate (float hz, double sr)
    {
        inc = (double) juce::jlimit (0.001f, 40.0f, hz) / juce::jmax (1.0, sr);
    }

    void reset() { phase = 0.0; value = 0.0f; }

    float next (int shape)
    {
        phase += inc;
        if (phase >= 1.0)
        {
            phase -= 1.0;
            randomValue = rng.nextFloat() * 2.0f - 1.0f;
        }

        switch (shape)
        {
            case 1:  value = (float) (4.0 * std::abs (phase - 0.5) - 1.0); break;
            case 2:  value = (float) (2.0 * phase - 1.0); break;
            case 3:  value = phase < 0.5 ? 1.0f : -1.0f; break;
            case 4:  value = randomValue; break;
            default: value = (float) std::sin (phase * juce::MathConstants<double>::twoPi); break;
        }

        return value;
    }
};

//==============================================================================
struct ModValues
{
    float pitch = 0.0f;
    float shape = 0.0f;
    float cutoff = 0.0f;
    float resonance = 0.0f;
    float shaper = 0.0f;
    float amp = 0.0f;
    float pan = 0.0f;
};

//==============================================================================
struct Voice
{
    bool held = false;
    int note = -1;
    float velocity = 0.0f;
    float randomValue = 0.0f;

    double phase = 0.0, phase2 = 0.0, phase3 = 0.0, subPhase = 0.0, fmPhase = 0.0;
    float lastFm = 0.0f;
    double glideNote = 60.0, targetNote = 60.0;

    juce::ADSR amp, mod;
    SVF svf1, svf2;
    Shaper shaper;
    juce::Random rng;

    void prepare (double sr)
    {
        amp.setSampleRate (sr);
        mod.setSampleRate (sr);
    }

    void updateEnvelopes (const EngineParams& p)
    {
        amp.setParameters ({ p.ampAttack, p.ampDecay, p.ampSustain, p.ampRelease });
        mod.setParameters ({ p.modAttack, p.modDecay, p.modSustain, p.modRelease });
    }

    void reset()
    {
        held = false;
        note = -1;
        phase = phase2 = phase3 = subPhase = fmPhase = 0.0;
        lastFm = 0.0f;
        svf1.reset();
        svf2.reset();
        shaper.reset();
        amp.reset();
        mod.reset();
    }

    void start (int midiNote, float vel, double startFrom, double sr)
    {
        if (! amp.isActive())
            reset();

        held = true;
        note = midiNote;
        velocity = juce::jlimit (0.0f, 1.0f, vel);
        randomValue = rng.nextFloat() * 2.0f - 1.0f;
        glideNote = startFrom;
        targetNote = midiNote;

        if (std::abs (startFrom - midiNote) < 0.001)
        {
            phase = phase2 = phase3 = subPhase = fmPhase = 0.0;
        }

        amp.noteOn();
        mod.noteOn();
    }

    void release()
    {
        held = false;
        amp.noteOff();
        mod.noteOff();
    }

    bool active() const { return amp.isActive(); }

    float render (const EngineParams& p, float lfo1, float lfo2, float modWheel,
                  double sr, float glideTime)
    {
        const float env1 = amp.getNextSample();
        const float env2 = mod.getNextSample();

        if (! amp.isActive())
            return 0.0f;

        const double smooth = glideTime > 0.0001
            ? 1.0 - std::exp (-1.0 / (glideTime * sr))
            : 1.0;
        glideNote += (targetNote - glideNote) * smooth;

        ModValues mv;
        for (const auto& route : p.routes)
        {
            if (std::abs (route.amount) < 0.01f)
                continue;
            if (route.source >= kNumModSources - 1 || route.destination >= kNumModDests - 1)
                continue;

            float src = 0.0f;
            switch (route.source)
            {
                case 0: src = lfo1; break;
                case 1: src = lfo2; break;
                case 2: src = env1; break;
                case 3: src = env2; break;
                case 4: src = velocity; break;
                case 5: src = modWheel; break;
                case 6: src = juce::jlimit (-1.0f, 1.0f, (float) (note - 60) / 36.0f); break;
                case 7: src = randomValue; break;
                default: break;
            }

            const float v = src * route.amount / 100.0f;

            switch (route.destination)
            {
                case 0: mv.pitch += v; break;
                case 1: mv.shape += v; break;
                case 2: mv.cutoff += v; break;
                case 3: mv.resonance += v; break;
                case 4: mv.shaper += v; break;
                case 5: mv.amp += v; break;
                case 6: mv.pan += v; break;
                default: break;
            }
        }

        const double noteValue = glideNote + (double) p.sourceTune + (double) (mv.pitch * 24.0f);
        const double freq = 440.0 * std::pow (2.0, (noteValue - 69.0) / 12.0);
        const double dt = juce::jlimit (0.0, 0.49, freq / sr);

        const float shape = clamp01 (p.sourceShape + mv.shape);
        const float aux = clamp01 (p.sourceAux);
        const float srcMix = clamp01 (p.sourceMix);

        float source = 0.0f;

        switch (p.sourceType)
        {
            case 0: // ABYSS: sine -> saw -> square morph + sub/noise
            {
                phase += dt;
                if (phase >= 1.0) phase -= 1.0;
                subPhase += dt * 0.5;
                if (subPhase >= 1.0) subPhase -= 1.0;

                const float saw = (float) (2.0 * phase - 1.0) - polyBlep (phase, dt);
                const float square = (phase < 0.5 ? 1.0f : -1.0f)
                    + polyBlep (phase, dt)
                    - polyBlep (std::fmod (phase + 0.5, 1.0), dt);
                const float sine = (float) std::sin (phase * juce::MathConstants<double>::twoPi);
                const float sub = (float) (2.0 * subPhase - 1.0) - polyBlep (subPhase, dt);
                const float noise = rng.nextFloat() * 2.0f - 1.0f;

                float base;
                if (shape < 0.5f)
                    base = sine + (saw - sine) * (shape * 2.0f);
                else
                    base = saw + (square - saw) * ((shape - 0.5f) * 2.0f);

                source = base * (1.0f - 0.25f * aux) + sub * 0.38f * aux + noise * 0.10f * srcMix;
                break;
            }

            case 1: // FRACTURE: 2-op FM
            {
                const double ratio = 0.5 + aux * 7.5;
                fmPhase += dt * ratio;
                if (fmPhase >= 1.0) fmPhase -= 1.0;

                const float fm = (float) std::sin (fmPhase * juce::MathConstants<double>::twoPi
                                                   + lastFm * srcMix * 5.0);
                lastFm = fm;
                phase += dt;
                if (phase >= 1.0) phase -= 1.0;
                source = (float) std::sin (phase * juce::MathConstants<double>::twoPi
                                           + shape * 7.0 * fm);
                break;
            }

            case 2: // MUTANT: three detuned saws + sub
            {
                const double detune = shape * 0.55;
                const double f2 = freq * std::pow (2.0, detune / 12.0);
                const double f3 = freq * std::pow (2.0, -detune / 12.0);
                const double dt2 = juce::jlimit (0.0, 0.49, f2 / sr);
                const double dt3 = juce::jlimit (0.0, 0.49, f3 / sr);

                phase += dt; if (phase >= 1.0) phase -= 1.0;
                phase2 += dt2; if (phase2 >= 1.0) phase2 -= 1.0;
                phase3 += dt3; if (phase3 >= 1.0) phase3 -= 1.0;
                subPhase += dt * 0.5; if (subPhase >= 1.0) subPhase -= 1.0;

                const float s1 = (float) (2.0 * phase - 1.0) - polyBlep (phase, dt);
                const float s2 = (float) (2.0 * phase2 - 1.0) - polyBlep (phase2, dt2);
                const float s3 = (float) (2.0 * phase3 - 1.0) - polyBlep (phase3, dt3);
                const float sub = (float) (2.0 * subPhase - 1.0);

                source = (s1 + s2 + s3) * 0.33f;
                source = source * (1.0f - 0.4f * aux) + sub * 0.45f * aux;
                source *= 0.80f;
                break;
            }

            default: // NOISE: pitched noise bed
            {
                const float cutoff = 120.0f * std::pow (2.0f, (p.sourceTune + 24.0f) / 6.0f);
                const float a = 1.0f - std::exp (-2.0f * juce::MathConstants<float>::pi
                                                 * juce::jlimit (30.0f, 16000.0f, cutoff)
                                                 / (float) sr);
                const float n = rng.nextFloat() * 2.0f - 1.0f;
                subPhase = subPhase + ((double) n - subPhase) * a;
                const float low = (float) subPhase;
                const float high = n - low;
                source = (low * (1.0f - shape) + high * shape) * (0.5f + 0.5f * aux);
                break;
            }
        }

        float cutoff = p.filterCutoff * std::pow (2.0f, mv.cutoff * 4.0f);
        cutoff = juce::jlimit (20.0f, (float) (sr * 0.45), cutoff);
        const float res = clamp01 (p.filterRes + mv.resonance);
        const float drive = 1.0f + clamp01 (p.filterDrive) * 8.0f;

        float filtered = svf1.process (softClip (source * drive), cutoff, res, sr, p.filterType);
        if (p.filterType == 1 || p.filterType == 3)
            filtered = svf2.process (filtered, cutoff, res, sr, p.filterType);

        source = source * (1.0f - clamp01 (p.filterMix)) + filtered * clamp01 (p.filterMix);

        source = shaper.process (source, p.shaperType,
                                 clamp01 (p.shaperAmount + mv.shaper),
                                 p.shaperTone, p.shaperBias, p.shaperMix, sr);

        const float ampLevel = env1 * velocity * juce::jlimit (0.0f, 2.0f, 1.0f + mv.amp);
        const float pan = juce::jlimit (-1.0f, 1.0f, mv.pan);

        return source * ampLevel * (pan > 0.0f ? 1.0f - pan : 1.0f);
    }
};

//==============================================================================
struct Motion
{
    std::vector<float> bufL, bufR;
    int write = 0;
    double phase = 0.0;
    float apL[4] {}, apR[4] {};
    juce::Random rng;

    struct Grain
    {
        bool active = false;
        double pos = 0.0, inc = 1.0;
        int age = 0, length = 0;
        float pan = 0.0f;
    };

    Grain grains[8];
    double spawnClock = 0.0;

    void prepare (double sr)
    {
        const int size = juce::jmax (1024, (int) (sr * 2.0));
        bufL.assign ((size_t) size, 0.0f);
        bufR.assign ((size_t) size, 0.0f);
        write = 0;
        phase = 0.0;
        spawnClock = 0.0;
        for (auto& g : grains) g = {};
        std::fill (std::begin (apL), std::end (apL), 0.0f);
        std::fill (std::begin (apR), std::end (apR), 0.0f);
    }

    float read (const std::vector<float>& b, double delaySamples) const
    {
        const double size = (double) b.size();
        double p = (double) write - delaySamples;
        while (p < 0.0) p += size;
        const int i0 = (int) p % (int) size;
        const int i1 = (i0 + 1) % (int) size;
        const float f = (float) (p - std::floor (p));
        return b[(size_t) i0] * (1.0f - f) + b[(size_t) i1] * f;
    }

    void process (float& l, float& r, const EngineParams& p, double sr)
    {
        if (bufL.empty())
            return;

        const float dryL = l, dryR = r;
        bufL[(size_t) write] = l;
        bufR[(size_t) write] = r;
        write = (write + 1) % (int) bufL.size();

        phase += p.motionRate / sr;
        if (phase >= 1.0) phase -= 1.0;
        const float lfo = (float) std::sin (phase * juce::MathConstants<double>::twoPi);
        const float depth = clamp01 (p.motionDepth);
        const float mix = clamp01 (p.motionMix);
        float wetL = l, wetR = r;

        switch (p.motionType)
        {
            case 0: // CHORUS
            {
                const double delay = (0.012 + 0.008 * depth * lfo) * sr;
                wetL = read (bufL, delay);
                wetR = read (bufR, delay * 1.04);
                break;
            }

            case 1: // PHASER
            {
                const float coeff = 0.2f + 0.6f * depth * (0.5f + 0.5f * lfo);
                auto stage = [] (float x, float& state, float c)
                {
                    const float y = -c * x + state;
                    state = x + c * y;
                    return y;
                };
                for (int s = 0; s < 4; ++s)
                {
                    wetL = stage (wetL, apL[s], coeff);
                    wetR = stage (wetR, apR[s], coeff * 1.03f);
                }
                break;
            }

            case 2: // FLANGER
            {
                const double delay = (0.0015 + 0.0035 * depth * (0.5f + 0.5f * lfo)) * sr;
                const float fb = juce::jlimit (0.0f, 0.9f, p.motionFeedback);
                wetL = read (bufL, delay);
                wetR = read (bufR, delay * 1.02);
                bufL[(size_t) write] += wetL * fb;
                bufR[(size_t) write] += wetR * fb;
                break;
            }

            default: // PARTICLE
            {
                const int size = (int) bufL.size();
                spawnClock -= 1.0 / sr;
                if (spawnClock <= 0.0)
                {
                    spawnClock = 1.0 / juce::jmax (0.5f, p.motionRate * 8.0f);
                    for (auto& g : grains)
                    {
                        if (g.active) continue;
                        g.active = true;
                        g.pos = rng.nextDouble() * (double) size;
                        g.inc = 1.0 + (rng.nextDouble() * 2.0 - 1.0) * 0.30;
                        g.age = 0;
                        g.length = (int) ((0.02 + 0.18 * depth) * sr);
                        g.pan = rng.nextFloat() * 2.0f - 1.0f;
                        break;
                    }
                }

                wetL = wetR = 0.0f;
                for (auto& g : grains)
                {
                    if (! g.active) continue;
                    const int i0 = (int) g.pos % size;
                    const float s = bufL[(size_t) i0];
                    const float w = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi
                                                            * (float) g.age / (float) juce::jmax (1, g.length));
                    const float v = s * w;
                    wetL += v * (1.0f - juce::jmax (0.0f, g.pan));
                    wetR += v * (1.0f + juce::jmin (0.0f, g.pan));
                    g.pos += g.inc;
                    if (g.pos >= (double) size) g.pos -= (double) size;
                    if (++g.age >= g.length) g.active = false;
                }
                wetL *= 0.35f;
                wetR *= 0.35f;
                break;
            }
        }

        l = dryL * (1.0f - mix) + wetL * mix;
        r = dryR * (1.0f - mix) + wetR * mix;
    }
};

//==============================================================================
struct Comb
{
    std::vector<float> buf;
    int idx = 0;
    float lp = 0.0f;

    void prepare (int size) { buf.assign ((size_t) juce::jmax (16, size), 0.0f); idx = 0; lp = 0.0f; }

    float process (float x, int delay, float fb, float damp)
    {
        if (buf.empty()) return 0.0f;
        delay = juce::jlimit (1, (int) buf.size() - 1, delay);
        const float read = buf[(size_t) ((idx - delay + (int) buf.size()) % (int) buf.size())];
        lp += (read - lp) * damp;
        buf[(size_t) idx] = x + lp * fb;
        idx = (idx + 1) % (int) buf.size();
        return read;
    }
};

struct Space
{
    std::vector<float> delayL, delayR;
    int write = 0;
    float toneL = 0.0f, toneR = 0.0f;
    Comb combL[4], combR[4];

    void prepare (double sr)
    {
        const int size = juce::jmax (1024, (int) (sr * 2.5));
        delayL.assign ((size_t) size, 0.0f);
        delayR.assign ((size_t) size, 0.0f);
        write = 0;
        toneL = toneR = 0.0f;
        for (int i = 0; i < 4; ++i)
        {
            combL[i].prepare ((int) (sr * 0.12));
            combR[i].prepare ((int) (sr * 0.12));
        }
    }

    float read (const std::vector<float>& b, double delaySamples) const
    {
        const double size = (double) b.size();
        double p = (double) write - delaySamples;
        while (p < 0.0) p += size;
        const int i0 = (int) p % (int) size;
        const int i1 = (i0 + 1) % (int) size;
        const float f = (float) (p - std::floor (p));
        return b[(size_t) i0] * (1.0f - f) + b[(size_t) i1] * f;
    }

    void process (float& l, float& r, const EngineParams& p, double sr)
    {
        if (delayL.empty())
            return;

        const float dryL = l, dryR = r;
        delayL[(size_t) write] = l;
        delayR[(size_t) write] = r;
        write = (write + 1) % (int) delayL.size();

        const float mix = clamp01 (p.spaceMix);
        float wetL = l, wetR = r;

        switch (p.spaceType)
        {
            case 0: // DELAY
            {
                const double time = 0.05 + clamp01 (p.spaceTime) * 1.45;
                const float fb = juce::jlimit (0.0f, 0.92f, p.spaceFeedback);
                wetL = read (delayL, time * sr);
                wetR = read (delayR, time * sr * 1.03);
                const float a = 0.05f + clamp01 (p.spaceTone) * 0.85f;
                toneL += (wetL - toneL) * a;
                toneR += (wetR - toneR) * a;
                wetL = toneL;
                wetR = toneR;
                delayL[(size_t) write] += wetL * fb;
                delayR[(size_t) write] += wetR * fb;
                break;
            }

            case 1: // REVERB
            {
                const float size = 0.55f + clamp01 (p.spaceTime) * 1.4f;
                const float fb = juce::jlimit (0.35f, 0.92f, 0.45f + p.spaceFeedback * 0.48f);
                const float damp = 0.15f + clamp01 (p.spaceTone) * 0.75f;
                static const float base[4] = { 0.0297f, 0.0371f, 0.0411f, 0.0437f };
                wetL = wetR = 0.0f;
                for (int i = 0; i < 4; ++i)
                {
                    const int dl = (int) (base[i] * size * (float) sr);
                    const int dr = (int) (base[i] * size * 1.07f * (float) sr);
                    wetL += combL[i].process (l, dl, fb, damp);
                    wetR += combR[i].process (r, dr, fb, damp);
                }
                wetL *= 0.25f;
                wetR *= 0.25f;
                break;
            }

            case 2: // RESONATOR
            {
                const float root = 110.0f;
                const float ratios[3] = { 1.0f, 1.4983f, 2.0f };
                const float fb = juce::jlimit (0.35f, 0.95f, 0.55f + p.spaceFeedback * 0.42f);
                const float damp = 0.2f + clamp01 (p.spaceTone) * 0.7f;
                wetL = wetR = 0.0f;
                for (int i = 0; i < 3; ++i)
                {
                    const int dl = (int) (sr / (root * ratios[i]));
                    wetL += combL[i].process (l, dl, fb, damp);
                    wetR += combR[i].process (r, dl + 3, fb, damp);
                }
                wetL *= 0.33f;
                wetR *= 0.33f;
                break;
            }

            default: // WIDTH
            {
                const float width = 0.2f + clamp01 (p.spaceTime) * 1.8f;
                const float mid = (l + r) * 0.5f;
                const float side = (l - r) * 0.5f * width;
                wetL = mid + side;
                wetR = mid - side;
                break;
            }
        }

        l = dryL * (1.0f - mix) + wetL * mix;
        r = dryR * (1.0f - mix) + wetR * mix;
    }
};

} // namespace

//==============================================================================
struct Engine::Impl
{
    double sampleRate = 44100.0;
    EngineParams params;
    Voice voices[kNumVoices];
    LFO lfo1, lfo2;
    Motion motion;
    Space space;
    int nextVoice = 0;
    int lastNote = 60;
    float modWheel = 0.0f;
    std::atomic<float> peakL { 0.0f }, peakR { 0.0f };

    void prepare (double sr)
    {
        sampleRate = juce::jmax (8000.0, sr);
        for (auto& v : voices) { v.prepare (sampleRate); v.reset(); }
        lfo1.setRate (params.lfo1Rate, sampleRate);
        lfo2.setRate (params.lfo2Rate, sampleRate);
        motion.prepare (sampleRate);
        space.prepare (sampleRate);
    }

    void applyParams (const EngineParams& p)
    {
        params = p;
        lfo1.setRate (p.lfo1Rate, sampleRate);
        lfo2.setRate (p.lfo2Rate, sampleRate);
        for (auto& v : voices) v.updateEnvelopes (p);
    }

    void startVoice (int note, float velocity)
    {
        int target = -1;
        for (int i = 0; i < kNumVoices; ++i)
        {
            const int idx = (nextVoice + i) % kNumVoices;
            if (! voices[idx].active()) { target = idx; break; }
        }
        if (target < 0)
            target = nextVoice;

        bool anyActive = false;
        for (const auto& v : voices) anyActive |= v.active();

        const double startFrom = (anyActive && params.glide > 0.0001f) ? (double) lastNote : note;
        voices[target].start (note, velocity, startFrom, sampleRate);
        nextVoice = (target + 1) % kNumVoices;
        lastNote = note;
    }

    void releaseVoice (int note)
    {
        for (auto& v : voices)
            if (v.note == note && v.held)
                v.release();
    }

    void process (juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midi)
    {
        const int numSamples = buffer.getNumSamples();
        auto* outL = buffer.getWritePointer (0);
        auto* outR = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : outL;

        struct Event { int pos; juce::MidiMessage msg; };
        std::vector<Event> events;
        for (const auto metadata : midi)
            events.push_back ({ metadata.samplePosition, metadata.getMessage() });
        size_t eventIndex = 0;

        float localPeakL = 0.0f, localPeakR = 0.0f;

        for (int i = 0; i < numSamples; ++i)
        {
            while (eventIndex < events.size() && events[eventIndex].pos <= i)
            {
                const auto msg = events[eventIndex].msg;
                if (msg.isNoteOn()) startVoice (msg.getNoteNumber(), msg.getFloatVelocity());
                else if (msg.isNoteOff()) releaseVoice (msg.getNoteNumber());
                else if (msg.isController() && msg.getControllerNumber() == 1)
                    modWheel = msg.getControllerValue() / 127.0f;
                ++eventIndex;
            }

            const float l1 = lfo1.next (params.lfo1Shape);
            const float l2 = lfo2.next (params.lfo2Shape);

            float l = 0.0f, r = 0.0f;
            for (auto& v : voices)
            {
                if (! v.active()) continue;
                const float s = v.render (params, l1, l2, modWheel, sampleRate, params.glide);
                l += s;
                r += s;
            }

            l *= 0.35f;
            r *= 0.35f;

            motion.process (l, r, params, sampleRate);
            space.process (l, r, params, sampleRate);

            l *= params.master;
            r *= params.master;

            outL[i] = l;
            if (outR != outL) outR[i] = r;

            localPeakL = juce::jmax (localPeakL, std::abs (l));
            localPeakR = juce::jmax (localPeakR, std::abs (r));
        }

        peakL.store (localPeakL);
        peakR.store (localPeakR);
    }
};

//==============================================================================
Engine::Engine() : impl (std::make_unique<Impl>()) {}
Engine::~Engine() = default;

void Engine::prepare (double sampleRate, int) { impl->prepare (sampleRate); }

void Engine::reset()
{
    for (auto& v : impl->voices) v.reset();
    impl->motion.prepare (impl->sampleRate);
    impl->space.prepare (impl->sampleRate);
    impl->peakL.store (0.0f);
    impl->peakR.store (0.0f);
}

void Engine::setParams (const EngineParams& p) { impl->applyParams (p); }
const EngineParams& Engine::getParams() const { return impl->params; }

void Engine::noteOn (int midiNote, float velocity) { impl->startVoice (midiNote, velocity); }
void Engine::noteOff (int midiNote) { impl->releaseVoice (midiNote); }

void Engine::allNotesOff()
{
    for (auto& v : impl->voices) v.release();
}

void Engine::process (juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midi, double)
{
    if (buffer.getNumChannels() == 0)
        return;
    impl->process (buffer, midi);
}

float Engine::peakLeft() const { return impl->peakL.load(); }
float Engine::peakRight() const { return impl->peakR.load(); }

bool Engine::hasActiveVoices() const
{
    for (const auto& v : impl->voices)
        if (v.active()) return true;
    return false;
}

} // namespace acna::modular
