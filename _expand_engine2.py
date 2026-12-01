from pathlib import Path
p = Path("Source/DSP/Engine.cpp")
s = p.read_text(encoding="utf-8")

s = s.replace("""    float localPeakL = 0.0f, localPeakR = 0.0f;

        for (int i = 0; i < numSamples; ++i)""", """    float localPeakL = 0.0f, localPeakR = 0.0f;
        float externalSample = 0.0f;

        for (int i = 0; i < numSamples; ++i)""")
# the indentation above differs; fix by direct marker
s = s.replace("""        float localPeakL = 0.0f, localPeakR = 0.0f;

        for (int i = 0; i < numSamples; ++i)
        {""", """        float localPeakL = 0.0f, localPeakR = 0.0f;
        float externalSample = 0.0f;

        for (int i = 0; i < numSamples; ++i)
        {
            externalSample = externalInput != nullptr ? externalInput[i] : 0.0f;""")

s = s.replace("""    void process (juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midi)
    {""", """    void process (juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midi,
                  const float* externalInput)
    {""")

anchor = "            case NodeType::output:"
new = '''            case NodeType::input:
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
                const float gains[3] = { p[0], p[1], p[2] };
                for (int i = 0; i < 3; ++i)
                    wet += s.hydra[i].process (in[0], bands[i], 0.55f, sr, 2) * gains[i];
                wet *= 0.7f;
                out[0] = in[0] * (1.0f - p[3]) + wet * p[3];
                break;
            }

            case NodeType::quant:
            {
                const int scale = juce::jlimit (0, 3, (int) std::floor (p[0] * 4.0f));
                const int root = (int) std::round (p[1] * 11.0f);
                int semis = (int) std::round (in[0] * 12.0f);
                static const int major[7] = { 0, 2, 4, 5, 7, 9, 11 };
                static const int minor[7] = { 0, 2, 3, 5, 7, 8, 10 };
                static const int penta[5] = { 0, 2, 4, 7, 9 };
                auto allowed = [scale, &major, &minor, &penta] (int s)
                {
                    if (scale == 0) return true;
                    if (scale == 3) return std::find (std::begin (penta), std::end (penta), s) != std::end (penta);
                    const int* set = scale == 1 ? major : minor;
                    return std::find (set, set + 7, s) != set + 7;
                };
                int best = semis;
                for (int d = 0; d < 6; ++d)
                {
                    if (allowed (((semis - d) % 12 + 12) % 12)) { best = semis - d; break; }
                    if (allowed (((semis + d) % 12 + 12) % 12)) { best = semis + d; break; }
                }
                out[0] = (best + root) / 12.0f;
                break;
            }

            case NodeType::output:'''
assert anchor in s
s = s.replace(anchor, new, 1)

s = s.replace("""void Engine::process (juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midi, double)
{
    if (buffer.getNumChannels() > 0)
        impl->process (buffer, midi);
}""", """void Engine::process (juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midi, double,
                      const float* externalInput)
{
    if (buffer.getNumChannels() > 0)
        impl->process (buffer, midi, externalInput);
}""")
p.write_text(s, encoding="utf-8")
print("engine modules + input added")
