#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <functional>
#include "DSP/Patch.h"

namespace acna::modular
{

class ModulePalette : public juce::Component
{
public:
    ModulePalette();
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;

    std::function<void (NodeType)> onAdd;

private:
    int rowAt (juce::Point<int>) const;
    juce::Rectangle<int> rowBounds (int) const;
    int hover = -1;
};

} // namespace acna::modular
