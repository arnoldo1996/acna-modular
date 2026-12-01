#include "UI/PatchBay.h"
#include "Core/Params.h"

namespace acna::modular
{

static const juce::Colour kCableColours[] = {
    theme::ice, theme::coral, theme::lime, theme::violet,
    theme::sand, juce::Colour (0xff8fc7ff), juce::Colour (0xff7bdc9a), juce::Colour (0xffff8fc0)
};

PatchBay::Row::Row (juce::AudioProcessorValueTreeState& state, int index)
{
    for (int i = 0; i < kNumModSources; ++i)
        source.addItem (kModSourceNames[i], i + 1);

    for (int i = 0; i < kNumModDests; ++i)
        destination.addItem (kModDestNames[i], i + 1);

    source.setColour (juce::ComboBox::backgroundColourId, theme::inset);
    destination.setColour (juce::ComboBox::backgroundColourId, theme::inset);

    depth.setSliderStyle (juce::Slider::LinearHorizontal);
    depth.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    depth.setColour (juce::Slider::trackColourId, kCableColours[index % 8].withAlpha (0.55f));
    depth.setTooltip ("Route depth");

    sourceAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
        state, ids::routeSource (index), source);
    destAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
        state, ids::routeDest (index), destination);
    depthAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        state, ids::routeAmount (index), depth);
}

PatchBay::PatchBay (juce::AudioProcessorValueTreeState& state) : apvts (state)
{
    for (int i = 0; i < kNumRoutes; ++i)
    {
        auto row = std::make_unique<Row> (apvts, i);
        addAndMakeVisible (row->source);
        addAndMakeVisible (row->destination);
        addAndMakeVisible (row->depth);
        rows.push_back (std::move (row));
    }
}

void PatchBay::resized()
{
    auto b = getLocalBounds().reduced (12, 6);
    b.removeFromTop (32);

    const int gap = 10;
    const int colW = (b.getWidth() - gap) / 2;
    const int rowH = 38;

    for (int i = 0; i < (int) rows.size(); ++i)
    {
        const int col = i / 6;
        const int row = i % 6;
        auto r = juce::Rectangle<int> (b.getX() + col * (colW + gap),
                                       b.getY() + row * rowH, colW, 34);

        auto& rr = *rows[(size_t) i];
        rr.source.setBounds (r.getX() + 6, r.getY() + 5, 92, 24);
        rr.destination.setBounds (r.getX() + 104, r.getY() + 5, 108, 24);
        rr.depth.setBounds (r.getX() + 220, r.getY() + 8, r.getWidth() - 230, 18);
    }
}

void PatchBay::paint (juce::Graphics& g)
{
    theme::drawCard (g, getLocalBounds().toFloat(), theme::violet, "PATCH BAY", "12 routes");

    auto b = getLocalBounds().reduced (12, 6);
    b.removeFromTop (32);
    const int gap = 10;
    const int colW = (b.getWidth() - gap) / 2;
    const int rowH = 38;

    for (int i = 0; i < (int) rows.size(); ++i)
    {
        const int col = i / 6;
        const int row = i % 6;
        auto r = juce::Rectangle<float> ((float) (b.getX() + col * (colW + gap)),
                                         (float) (b.getY() + row * rowH),
                                         (float) colW, 34.0f);

        g.setColour (theme::inset.withAlpha (0.55f));
        g.fillRoundedRectangle (r, 5.0f);

        const auto& rr = *rows[(size_t) i];
        const int src = rr.source.getSelectedId() - 1;
        const auto cable = (src >= 0 && src < 8) ? kCableColours[src] : theme::lineStrong;
        const float amount = (float) rr.depth.getValue();

        g.setColour (cable.withAlpha (amount > 0.01f ? 0.55f : 0.12f));
        juce::Path cablePath;
        cablePath.startNewSubPath (r.getX() + 8.0f, r.getBottom() - 3.0f);
        cablePath.cubicTo (r.getX() + r.getWidth() * 0.35f, r.getBottom() + 4.0f,
                           r.getX() + r.getWidth() * 0.65f, r.getBottom() + 4.0f,
                           r.getRight() - 8.0f, r.getBottom() - 3.0f);
        g.strokePath (cablePath, juce::PathStrokeType (1.5f));

        theme::drawJack (g, { r.getX() + 2.0f, r.getCentreY() }, 3.5f, cable, amount > 0.01f);
        theme::drawJack (g, { r.getRight() - 2.0f, r.getCentreY() }, 3.5f, cable, amount > 0.01f);
    }
}

} // namespace acna::modular
