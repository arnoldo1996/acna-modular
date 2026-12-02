#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <memory>
#include <vector>
#include "UI/Theme.h"
#include "UI/PatchCanvas.h"
#include "UI/ModulePalette.h"

class ACNAModularProcessor;

class ACNAModularEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit ACNAModularEditor (ACNAModularProcessor&);
    ~ACNAModularEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;

private:
    void timerCallback() override;
    void refreshPresetBox();
    void loadPresetId (int id);
    void savePatch();
    void loadPatch();

    ACNAModularProcessor& proc;
    acna::modular::theme::PaperLnf lnf;

    acna::modular::PatchCanvas canvas;
    acna::modular::ModulePalette palette;
    juce::MidiKeyboardComponent keyboard;

    juce::ComboBox presetBox;
    juce::TextButton prev { "<" }, next { ">" }, initBtn { "INIT" },
                     saveBtn { "SAVE" }, loadBtn { "LOAD" };
    juce::Slider master;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> masterAttach;
    acna::modular::theme::Meter meter;

    juce::Rectangle<int> statusArea;
    juce::String statusText;
    std::vector<juce::File> userFiles;
    int localRevision = -1;
    int tick = 0;
    int snapshotTick = -1;
    juce::String snapshotPath;
    float meterL = 0.0f, meterR = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ACNAModularEditor)
};
