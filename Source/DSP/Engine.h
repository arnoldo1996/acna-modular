#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <memory>
#include "DSP/Patch.h"

namespace acna::modular
{

class Engine
{
public:
    Engine();
    ~Engine();

    void prepare (double sampleRate, int maximumBlockSize);
    void reset();

    void setPatch (std::shared_ptr<const Patch>);
    std::shared_ptr<const Patch> getPatch() const;

    void noteOn (int midiNote, float velocity);
    void noteOff (int midiNote);
    void allNotesOff();

    void process (juce::AudioBuffer<float>&, const juce::MidiBuffer&, double bpm,
                  const float* externalInput = nullptr);

    float peakLeft() const;
    float peakRight() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Engine)
};

} // namespace acna::modular
