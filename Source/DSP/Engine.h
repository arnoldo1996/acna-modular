#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <memory>

namespace acna::modular
{

constexpr int kNumVoices = 8;
constexpr int kNumRoutes = 12;

// Module families -----------------------------------------------------------
inline const char* const kSourceNames[] = { "ABYSS", "FRACTURE", "MUTANT", "NOISE" };
inline const char* const kFilterNames[] = { "LP 12", "LP 24", "HP 12", "HP 24", "BP 12" };
inline const char* const kShaperNames[] = { "CLEAN", "FOLD", "CRUSH", "TAPE" };
inline const char* const kMotionNames[] = { "CHORUS", "PHASER", "FLANGER", "PARTICLE" };
inline const char* const kSpaceNames[]  = { "DELAY", "REVERB", "RESONATOR", "WIDTH" };
inline const char* const kLfoShapeNames[] = { "SINE", "TRIANGLE", "SAW", "SQUARE", "RANDOM" };

inline const char* const kModSourceNames[] = {
    "LFO 1", "LFO 2", "ENV 1", "ENV 2", "VELOCITY", "MOD WHEEL", "KEY TRACK", "RANDOM", "NONE"
};
inline const char* const kModDestNames[] = {
    "PITCH", "SHAPE", "CUTOFF", "RESONANCE", "SHAPER", "AMP", "PAN", "NONE"
};

constexpr int kNumSources = (int) (sizeof (kSourceNames) / sizeof (kSourceNames[0]));
constexpr int kNumFilters = (int) (sizeof (kFilterNames) / sizeof (kFilterNames[0]));
constexpr int kNumShapers = (int) (sizeof (kShaperNames) / sizeof (kShaperNames[0]));
constexpr int kNumMotions = (int) (sizeof (kMotionNames) / sizeof (kMotionNames[0]));
constexpr int kNumSpaces  = (int) (sizeof (kSpaceNames) / sizeof (kSpaceNames[0]));
constexpr int kNumLfoShapes = (int) (sizeof (kLfoShapeNames) / sizeof (kLfoShapeNames[0]));
constexpr int kNumModSources = (int) (sizeof (kModSourceNames) / sizeof (kModSourceNames[0]));
constexpr int kNumModDests   = (int) (sizeof (kModDestNames) / sizeof (kModDestNames[0]));

//==============================================================================
struct ModRoute
{
    int source = 0;
    int destination = 0;
    float amount = 0.0f;   // -100..100
};

struct EngineParams
{
    int sourceType = 0;
    int filterType = 1;
    int shaperType = 0;
    int motionType = 0;
    int spaceType  = 0;

    float sourceTune = 0.0f;      // semitones
    float sourceShape = 0.28f;
    float sourceAux = 0.10f;
    float sourceMix = 0.15f;

    float filterCutoff = 1200.0f; // Hz
    float filterRes = 0.20f;
    float filterDrive = 0.10f;
    float filterMix = 1.0f;

    float shaperAmount = 0.18f;
    float shaperTone = 0.65f;
    float shaperBias = 0.0f;
    float shaperMix = 1.0f;

    float motionRate = 0.45f;
    float motionDepth = 0.45f;
    float motionFeedback = 0.18f;
    float motionMix = 0.0f;

    float spaceTime = 0.35f;
    float spaceFeedback = 0.30f;
    float spaceTone = 0.55f;
    float spaceMix = 0.0f;

    float ampAttack = 0.006f;
    float ampDecay = 0.30f;
    float ampSustain = 0.72f;
    float ampRelease = 0.45f;

    float modAttack = 0.004f;
    float modDecay = 0.35f;
    float modSustain = 0.0f;
    float modRelease = 0.30f;

    float lfo1Rate = 0.45f;
    float lfo2Rate = 0.85f;
    int lfo1Shape = 0;
    int lfo2Shape = 0;

    float glide = 0.0f;
    float master = 0.80f;

    ModRoute routes[kNumRoutes];
};

//==============================================================================
class Engine
{
public:
    Engine();
    ~Engine();

    void prepare (double sampleRate, int maximumBlockSize);
    void reset();

    void setParams (const EngineParams&);
    const EngineParams& getParams() const;

    void noteOn (int midiNote, float velocity);
    void noteOff (int midiNote);
    void allNotesOff();

    void process (juce::AudioBuffer<float>&, const juce::MidiBuffer&, double bpm);

    float peakLeft() const;
    float peakRight() const;
    bool hasActiveVoices() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Engine)
};

} // namespace acna::modular
