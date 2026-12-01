#include "UI/ModPanel.h"
#include "Core/Params.h"

namespace acna::modular
{

static void fillShapes (juce::ComboBox& box)
{
    for (int i = 0; i < kNumLfoShapes; ++i)
        box.addItem (kLfoShapeNames[i], i + 1);
    box.setColour (juce::ComboBox::backgroundColourId, theme::inset);
}

ModPanel::ModPanel (juce::AudioProcessorValueTreeState& state)
    : apvts (state),
      lfo1Rate (state, ids::lfo1Rate, "RATE", theme::ice, 34.0f),
      lfo2Rate (state, ids::lfo2Rate, "RATE", theme::ice, 34.0f)
{
    fillShapes (lfo1Shape);
    fillShapes (lfo2Shape);
    addAndMakeVisible (lfo1Shape);
    addAndMakeVisible (lfo2Shape);

    lfo1ShapeAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
        apvts, ids::lfo1Shape, lfo1Shape);
    lfo2ShapeAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
        apvts, ids::lfo2Shape, lfo2Shape);

    addAndMakeVisible (lfo1Rate);
    addAndMakeVisible (lfo2Rate);

    const char* ampIds[4] = { ids::ampAttack, ids::ampDecay, ids::ampSustain, ids::ampRelease };
    const char* modIds[4] = { ids::modAttack, ids::modDecay, ids::modSustain, ids::modRelease };
    const char* labels[4] = { "A", "D", "S", "R" };

    for (int i = 0; i < 4; ++i)
    {
        ampEnv[(size_t) i] = std::make_unique<theme::Knob> (apvts, ampIds[i], labels[i], theme::coral, 30.0f);
        modEnv[(size_t) i] = std::make_unique<theme::Knob> (apvts, modIds[i], labels[i], theme::violet, 30.0f);
        addAndMakeVisible (*ampEnv[(size_t) i]);
        addAndMakeVisible (*modEnv[(size_t) i]);
    }
}

void ModPanel::resized()
{
    auto b = getLocalBounds().reduced (12, 6);
    b.removeFromTop (32);

    lfo1Rate.setBounds (b.getX() + 66, b.getY() + 2, 42, 56);
    lfo1Shape.setBounds (b.getX() + 124, b.getY() + 16, 130, 22);

    lfo2Rate.setBounds (b.getX() + 66, b.getY() + 58, 42, 56);
    lfo2Shape.setBounds (b.getX() + 124, b.getY() + 72, 130, 22);

    const int envY = b.getY() + 122;
    const int kw = 54;
    for (int i = 0; i < 4; ++i)
    {
        ampEnv[(size_t) i]->setBounds (b.getX() + 66 + i * kw, envY, kw, 62);
        modEnv[(size_t) i]->setBounds (b.getX() + 66 + i * kw, envY + 78, kw, 62);
    }
}

void ModPanel::paint (juce::Graphics& g)
{
    theme::drawCard (g, getLocalBounds().toFloat(), theme::ice,
                     "MODULATORS", "2 LFO  ·  2 ENVELOPES");

    auto b = getLocalBounds().reduced (12, 6);
    b.removeFromTop (32);

    auto label = [&g] (int x, int y, const juce::String& text, juce::Colour colour)
    {
        g.setColour (colour);
        g.setFont (theme::titleFont (8.5f));
        g.drawText (text, x, y, 58, 14, juce::Justification::centredLeft, false);
    };

    label (b.getX() + 2, b.getY() + 23, "LFO 1", theme::ice);
    label (b.getX() + 2, b.getY() + 79, "LFO 2", theme::ice);
    label (b.getX() + 2, b.getY() + 142, "ENV 1", theme::coral);
    label (b.getX() + 2, b.getY() + 220, "ENV 2", theme::violet);

    g.setColour (theme::line);
    g.fillRect (b.getX() + 66, b.getY() + 114, b.getWidth() - 78, 1);
    g.fillRect (b.getX() + 66, b.getY() + 198, b.getWidth() - 78, 1);

    const int legendY = b.getBottom() - 36;
    g.setColour (theme::line);
    g.fillRect (b.getX() + 2, legendY - 8, b.getWidth() - 4, 1);

    g.setColour (theme::textOff);
    g.setFont (theme::mono (7.0f));
    g.drawText ("SOURCES  LFO1 · LFO2 · ENV1 · ENV2 · VEL · MOD · KEY · RND",
                b.getX() + 2, legendY, b.getWidth() - 4, 11,
                juce::Justification::centredLeft, false);
    g.drawText ("ROUTES   PITCH · SHAPE · CUTOFF · RES · SHAPER · AMP · PAN",
                b.getX() + 2, legendY + 13, b.getWidth() - 4, 11,
                juce::Justification::centredLeft, false);
}

} // namespace acna::modular
