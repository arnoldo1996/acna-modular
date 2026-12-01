#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <functional>
#include <map>
#include <vector>
#include "DSP/Patch.h"

namespace acna::modular
{

class PatchCanvas : public juce::Component
{
public:
    PatchCanvas();

    void setPatch (Patch);
    Patch getPatch() const { return patch; }
    void addNode (NodeType, juce::Point<int> at = {});

    std::function<void (const Patch&)> onPatchChanged;
    std::function<void (const juce::String&)> onStatus;

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    bool keyPressed (const juce::KeyPress&) override;

private:
    juce::Rectangle<float> nodeRect (const PatchNode&) const;
    juce::Point<float> portPos (const PatchNode&, int port, bool input) const;
    int portAt (juce::Point<float>, int& nodeId, int& port, bool& input) const;
    int nodeAt (juce::Point<float>) const;
    int controlAt (juce::Point<float>, int& nodeId, int& param, juce::Rectangle<float>& area) const;
    int cableAt (juce::Point<float>) const;

    void drawNode (juce::Graphics&, const PatchNode&, bool selected);
    int visualHeight (NodeType) const;
    juce::Rectangle<float> visualRect (const PatchNode&) const;
    juce::Rectangle<float> sampleButtonRect (const PatchNode&) const;
    std::vector<float> getPeaks (const juce::String& path);
    void drawControl (juce::Graphics&, const PatchNode&, int param, juce::Rectangle<float> area);
    void drawCable (juce::Graphics&, juce::Point<float> a, juce::Point<float> b,
                    juce::Colour, bool highlight);
    juce::String formatParam (NodeType, int param, float value) const;
    void commit();
    void setStatus (const juce::String&);

    Patch patch;
    int selectedNode = -1;
    int selectedCable = -1;

    int dragNode = -1;
    juce::Point<float> dragOffset;

    int cableNode = -1, cablePort = -1;
    bool cableDragging = false;
    juce::Point<float> cablePoint;

    int controlNode = -1, controlParam = -1;
    juce::Rectangle<float> controlArea;
    int envNode = -1, envParam = -1;
    int hoverNode = -1, hoverPort = -1;
    bool hoverInput = false;
    std::map<juce::String, std::vector<float>> sampleCache;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PatchCanvas)
};

} // namespace acna::modular
