#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <array>
#include <memory>
#include "UI/Theme.h"
#include "UI/ModuleCard.h"
#include "UI/PatchBay.h"
#include "UI/ModPanel.h"

class ACNAModularProcessor;

class ACNAModularEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit ACNAModularEditor (ACNAModularProcessor&);
    ~ACNAModularEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void refreshPresetBox();
    void showSaveDialog();

    ACNAModularProcessor& proc;
    acna::modular::theme::ModularLnf lnf;

    std::array<std::unique_ptr<acna::modular::ModuleCard>, 5> modules;
    acna::modular::PatchBay patchBay;
    acna::modular::ModPanel modPanel;
    juce::MidiKeyboardComponent keyboard;

    juce::ComboBox presetBox;
    juce::TextButton prev { "<" }, next { ">" }, initBtn { "INIT" },
                     saveBtn { "SAVE" }, loadBtn { "LOAD" };
    acna::modular::theme::Knob master;
    acna::modular::theme::Meter meter;

    int tick = 0;
    float meterL = 0.0f, meterR = 0.0f;
    int snapshotTick = -1;
    juce::String snapshotPath;
    juce::Rectangle<int> signalArea;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ACNAModularEditor)
};
