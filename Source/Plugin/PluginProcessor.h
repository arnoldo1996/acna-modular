#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <atomic>
#include <memory>
#include <mutex>
#include "Core/Params.h"
#include "DSP/Engine.h"
#include "DSP/Patch.h"

class ACNAModularProcessor : public juce::AudioProcessor
{
public:
    ACNAModularProcessor();
    ~ACNAModularProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "ACNA MODULAR"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 3.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    //==== Patch API (message thread) =========================================
    acna::modular::Patch getPatchCopy() const;
    void setPatch (acna::modular::Patch);
    int getPatchRevision() const { return revision.load(); }

    int getNumFactoryPatches() const { return acna::modular::numFactoryPatches(); }
    juce::String getFactoryName (int index) const { return acna::modular::factoryPatchName (index); }
    void loadFactoryPatch (int index);

    juce::String getPatchName() const;
    void setPatchName (const juce::String&);

    juce::File patchDirectory() const { return acna::modular::factoryPatchDirectory(); }
    bool savePatchToFile (const juce::File&);
    bool loadPatchFromFile (const juce::File&);

    juce::AudioProcessorValueTreeState apvts;
    acna::modular::Engine engine;
    juce::MidiKeyboardState keyboardState;
    juce::AudioBuffer<float> fxInput;
    std::atomic<double> hostBpm { 120.0 };

private:
    mutable std::mutex patchMutex;
    std::shared_ptr<acna::modular::Patch> currentPatch;
    std::atomic<int> revision { 0 };
    juce::String patchName { "Init Patch" };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ACNAModularProcessor)
};
