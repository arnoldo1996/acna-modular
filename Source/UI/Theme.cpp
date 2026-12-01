#include "UI/Theme.h"

namespace acna::modular::theme
{

void drawJack (juce::Graphics& g, juce::Point<float> c, float r, juce::Colour colour, bool filled)
{
    g.setColour (paper);
    g.fillEllipse (c.x - r, c.y - r, r * 2.0f, r * 2.0f);
    g.setColour (colour);
    g.drawEllipse (c.x - r, c.y - r, r * 2.0f, r * 2.0f, 1.4f);
    if (filled)
        g.fillEllipse (c.x - r * 0.40f, c.y - r * 0.40f, r * 0.80f, r * 0.80f);
}

void drawPanel (juce::Graphics& g, juce::Rectangle<float> b, juce::Colour fill)
{
    g.setColour (fill);
    g.fillRect (b);
    g.setColour (ink);
    g.drawRect (b, 1.0f);
}

juce::Colour clusterColour (int cluster)
{
    switch (cluster)
    {
        case 0: return audio;
        case 1: return selected;
        case 2: return cv;
        case 3: return gate;
        default: return muted;
    }
}

//==============================================================================
void Meter::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    const float h = (b.getHeight() - 2.0f) * 0.5f;
    auto rowL = b.withHeight (h);
    auto rowR = b.withTrimmedTop (h + 2.0f).withHeight (h);

    auto drawRow = [&g] (juce::Rectangle<float> r, float level)
    {
        const int segments = 22;
        const float gap = 1.0f;
        const float w = (r.getWidth() - gap * (segments - 1)) / (float) segments;
        const float db = juce::Decibels::gainToDecibels (juce::jmax (1.0e-6f, level));
        const float t = juce::jlimit (0.0f, 1.0f, (db + 60.0f) / 60.0f);
        const int lit = (int) std::round (t * segments);

        for (int i = 0; i < segments; ++i)
        {
            auto seg = juce::Rectangle<float> (r.getX() + i * (w + gap), r.getY(), w, r.getHeight());
            g.setColour (line);
            g.fillRect (seg);
            if (i < lit)
            {
                g.setColour (i > segments - 3 ? danger : ink);
                g.fillRect (seg);
            }
        }
    };

    drawRow (rowL, left);
    drawRow (rowR, right);
}

//==============================================================================
PaperLnf::PaperLnf() : LookAndFeel_V4 (getLightColourScheme())
{
    setColour (juce::PopupMenu::backgroundColourId, paper);
    setColour (juce::PopupMenu::textColourId, ink);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, ink);
    setColour (juce::PopupMenu::highlightedTextColourId, paper);

    setColour (juce::ComboBox::backgroundColourId, paper);
    setColour (juce::ComboBox::outlineColourId, ink);
    setColour (juce::ComboBox::textColourId, ink);
    setColour (juce::ComboBox::arrowColourId, ink);
    setColour (juce::ComboBox::focusedOutlineColourId, ink);

    setColour (juce::TextButton::buttonColourId, paper);
    setColour (juce::TextButton::buttonOnColourId, ink);
    setColour (juce::TextButton::textColourOffId, ink);
    setColour (juce::TextButton::textColourOnId, paper);

    setColour (juce::Slider::thumbColourId, ink);
    setColour (juce::Slider::trackColourId, ink);
    setColour (juce::Slider::backgroundColourId, line);
    setColour (juce::Label::textColourId, ink);
    setColour (juce::TextEditor::backgroundColourId, paper);
    setColour (juce::TextEditor::textColourId, ink);
    setColour (juce::TextEditor::outlineColourId, ink);
    setColour (juce::TextEditor::focusedOutlineColourId, ink);
    setColour (juce::ListBox::backgroundColourId, paper);
    setColour (juce::ListBox::outlineColourId, ink);
}

void PaperLnf::drawButtonBackground (juce::Graphics& g, juce::Button& button,
                                     const juce::Colour& background,
                                     bool highlighted, bool down)
{
    if (background.isTransparent()) return;

    auto b = button.getLocalBounds().toFloat().reduced (0.5f);
    auto fill = (down || button.getToggleState()) ? ink : (highlighted ? line : paper);
    g.setColour (fill);
    g.fillRect (b);
    g.setColour (ink);
    g.drawRect (b, 1.0f);
}

void PaperLnf::drawComboBox (juce::Graphics& g, int width, int height, bool,
                             int, int, int, int, juce::ComboBox&)
{
    auto b = juce::Rectangle<float> (0.0f, 0.0f, (float) width, (float) height).reduced (0.5f);
    g.setColour (paper);
    g.fillRect (b);
    g.setColour (ink);
    g.drawRect (b, 1.0f);

    juce::Path arrow;
    const float ax = b.getRight() - 12.0f;
    const float ay = b.getCentreY() - 1.0f;
    arrow.addTriangle (ax - 4.0f, ay - 2.0f, ax + 4.0f, ay - 2.0f, ax, ay + 3.0f);
    g.fillPath (arrow);
}

void PaperLnf::drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height,
                                 float sliderPos, float minSliderPos, float maxSliderPos,
                                 juce::Slider::SliderStyle style, juce::Slider& slider)
{
    if (style != juce::Slider::LinearHorizontal && style != juce::Slider::LinearBar)
    {
        LookAndFeel_V4::drawLinearSlider (g, x, y, width, height, sliderPos,
                                         minSliderPos, maxSliderPos, style, slider);
        return;
    }

    juce::ignoreUnused (minSliderPos, maxSliderPos);

    auto b = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height);
    auto track = b.withSizeKeepingCentre (b.getWidth(), 1.0f);
    g.setColour (line);
    g.fillRect (track);

    const float t = juce::jlimit (0.0f, 1.0f, (sliderPos - (float) x) / juce::jmax (1.0f, (float) width));
    g.setColour (ink);
    g.fillRect (track.withWidth (track.getWidth() * t));

    auto thumb = juce::Rectangle<float> (3.0f, 12.0f)
                     .withCentre ({ juce::jlimit (b.getX() + 1.5f, b.getRight() - 1.5f, sliderPos),
                                    b.getCentreY() });
    g.fillRect (thumb);
}

} // namespace acna::modular::theme
