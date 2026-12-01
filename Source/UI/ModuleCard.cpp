#include "UI/ModuleCard.h"

namespace acna::modular
{

ModuleCard::ModuleCard (juce::AudioProcessorValueTreeState& state, juce::String title,
                        juce::String typeId, const juce::StringArray& typeNames,
                        juce::Colour accentColourIn, std::array<KnobSpec, 4> specs)
    : apvts (state), cardTitle (std::move (title)), typeParameter (std::move (typeId)),
      types (typeNames), accentColour (accentColourIn), knobSpecs (std::move (specs))
{
    for (int i = 0; i < types.size(); ++i)
        typeBox.addItem (types[i], i + 1);

    typeBox.setColour (juce::ComboBox::backgroundColourId, theme::inset);
    typeBox.setColour (juce::ComboBox::outlineColourId, theme::line);
    typeBox.setColour (juce::ComboBox::textColourId, theme::text);
    addAndMakeVisible (typeBox);

    typeAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
        apvts, typeParameter, typeBox);

    typeBox.onChange = [this] { refreshLabels(); };

    for (auto& spec : knobSpecs)
    {
        auto k = std::make_unique<theme::Knob> (apvts, spec.id, "", accentColour, 52.0f);
        addAndMakeVisible (*k);
        knobs.push_back (std::move (k));
    }

    refreshLabels();
}

void ModuleCard::refreshLabels()
{
    const int typeIndex = juce::jlimit (0, juce::jmax (0, types.size() - 1),
                                        typeBox.getSelectedId() - 1);

    for (size_t i = 0; i < knobs.size(); ++i)
    {
        const auto& labels = knobSpecs[i].labels;
        if (! labels.empty())
            knobs[i]->setLabel (labels[(size_t) juce::jmin ((int) labels.size() - 1, typeIndex)]);
    }

    repaint();
}

void ModuleCard::resized()
{
    auto b = getLocalBounds().reduced (12, 6);
    b.removeFromTop (26);

    typeBox.setBounds (b.getX(), b.getY() + 4, b.getWidth(), 22);
    b.removeFromTop (34);

    const int cw = b.getWidth() / 2;
    const int ch = b.getHeight() / 2;

    for (int i = 0; i < (int) knobs.size(); ++i)
    {
        const int col = i % 2;
        const int row = i / 2;
        knobs[(size_t) i]->setBounds (b.getX() + col * cw + 2,
                                      b.getY() + row * ch + 2,
                                      cw - 4, ch - 4);
    }
}

void ModuleCard::paint (juce::Graphics& g)
{
    juce::String subtitle = "MODULE";
    if (cardTitle == "SOURCE")      subtitle = "OSCILLATOR";
    else if (cardTitle == "FILTER") subtitle = "TONE";
    else if (cardTitle == "SHAPER") subtitle = "COLOUR";
    else if (cardTitle == "MOTION") subtitle = "MODULATION";
    else if (cardTitle == "SPACE")  subtitle = "AMBIENCE";

    theme::drawCard (g, getLocalBounds().toFloat(), accentColour, cardTitle, subtitle);

    // modular jack sockets along the top-right edge
    for (int i = 0; i < 3; ++i)
        theme::drawJack (g, { (float) getWidth() - 14.0f - i * 12.0f, 12.0f }, 3.2f,
                         accentColour.withAlpha (0.8f), i == 0);
}

} // namespace acna::modular
