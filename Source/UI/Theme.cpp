#include "UI/Theme.h"

#include <cmath>

namespace acna::modular::theme
{

void drawCard (juce::Graphics& g, juce::Rectangle<float> bounds, juce::Colour accent,
               const juce::String& title, const juce::String& subtitle)
{
    g.setColour (panel);
    g.fillRoundedRectangle (bounds, 10.0f);
    g.setColour (line);
    g.drawRoundedRectangle (bounds.reduced (0.5f), 10.0f, 1.0f);

    g.setColour (accent);
    g.fillRoundedRectangle (bounds.getX() + 12.0f, bounds.getY() + 0.5f,
                            juce::jmin (64.0f, bounds.getWidth() * 0.25f), 3.0f, 1.5f);

    g.setColour (text);
    g.setFont (titleFont (10.0f));
    g.drawText (title.toUpperCase(), bounds.reduced (14.0f, 0.0f).withHeight (22.0f),
                juce::Justification::centredLeft, false);

    if (subtitle.isNotEmpty())
    {
        g.setColour (textOff);
        g.setFont (font (8.0f));
        g.drawText (subtitle.toUpperCase(), bounds.reduced (14.0f, 0.0f).withTrimmedTop (18.0f).withHeight (14.0f),
                    juce::Justification::centredLeft, false);
    }
}

void drawJack (juce::Graphics& g, juce::Point<float> centre, float radius,
               juce::Colour ring, bool filled)
{
    g.setColour (inset);
    g.fillEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f);
    g.setColour (ring);
    g.drawEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f, 1.4f);
    g.setColour (filled ? ring : ring.withAlpha (0.25f));
    g.fillEllipse (centre.x - radius * 0.42f, centre.y - radius * 0.42f,
                   radius * 0.84f, radius * 0.84f);
}

//==============================================================================
Knob::Knob (juce::AudioProcessorValueTreeState& apvts, const juce::String& paramId,
            juce::String labelText, juce::Colour accentColour, float diameter)
    : state (apvts), label (std::move (labelText)), accent (accentColour)
{
    id = paramId;
    setSliderStyle (juce::Slider::RotaryVerticalDrag);
    setRotaryParameters (juce::MathConstants<float>::pi * 1.22f,
                         juce::MathConstants<float>::pi * 2.78f, true);
    setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    setMouseDragSensitivity (150);

    if (auto* p = state.getParameter (id))
    {
        setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue()));
        setTooltip (p->getName (64));
    }

    attach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (state, id, *this);
    setSize ((int) diameter, (int) diameter + 30);
}

static juce::String formatKnobValue (const juce::String& id, double v, juce::Range<double> range)
{
    auto pct = [v] { return juce::String ((int) std::round (v * 100.0)) + "%"; };

    if (id == "master")
        return juce::String (v, 2);

    if (id.contains ("cutoff"))
        return v >= 1000.0 ? juce::String (v / 1000.0, 2) + " kHz"
                           : juce::String ((int) std::round (v)) + " Hz";

    if (id.contains ("rate"))
        return juce::String (v, v < 10.0 ? 2 : 1) + " Hz";

    if (id == "glide" || (id.startsWith ("amp_") && ! id.endsWith ("_s"))
        || (id.startsWith ("env2_") && ! id.endsWith ("_s")))
        return juce::String (v, v < 1.0 ? 3 : 2) + " s";

    if (id == "src_tune")
        return (v >= 0.0 ? "+" : "") + juce::String (v, 1) + " st";

    if (range.getStart() >= -0.001 && range.getEnd() <= 1.001)
        return pct();

    if (range.getStart() >= -100.5 && range.getEnd() <= 100.5)
        return juce::String ((int) std::round (v)) + "%";

    return juce::String (v, 2);
}

void Knob::paint (juce::Graphics& g)
{
    auto area = getLocalBounds().toFloat();
    const float d = juce::jmin (area.getWidth(), area.getHeight() - 28.0f);
    auto circle = juce::Rectangle<float> (d, d).withCentre ({ area.getCentreX(), area.getY() + d * 0.5f });

    const float radius = d * 0.5f - 3.0f;
    const float t = (float) valueToProportionOfLength (getValue());
    const float a0 = juce::MathConstants<float>::pi * 1.22f;
    const float a1 = juce::MathConstants<float>::pi * 2.78f;
    const float angle = a0 + t * (a1 - a0);

    g.setColour (inset);
    g.fillEllipse (circle);
    g.setColour (line);
    g.drawEllipse (circle, 1.0f);

    juce::Path track;
    track.addCentredArc (circle.getCentreX(), circle.getCentreY(), radius, radius, 0.0f, a0, a1, true);
    g.setColour (lineStrong);
    g.strokePath (track, juce::PathStrokeType (2.4f, juce::PathStrokeType::curved,
                                               juce::PathStrokeType::rounded));

    if (t > 0.001f)
    {
        juce::Path arc;
        arc.addCentredArc (circle.getCentreX(), circle.getCentreY(), radius, radius, 0.0f, a0, angle, true);
        g.setColour (accent);
        g.strokePath (arc, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved,
                                                 juce::PathStrokeType::rounded));
    }

    const float px = circle.getCentreX() + std::sin (angle) * (radius - 5.0f);
    const float py = circle.getCentreY() - std::cos (angle) * (radius - 5.0f);
    g.setColour (text);
    g.drawLine (circle.getCentreX(), circle.getCentreY(), px, py, 2.0f);
    g.setColour (accent);
    g.fillEllipse (px - 2.2f, py - 2.2f, 4.4f, 4.4f);
    g.fillEllipse (circle.getCentreX() - 1.2f, circle.getCentreY() - 1.2f, 2.4f, 2.4f);

    auto textArea = area.withTrimmedTop (d + 2.0f).toNearestInt();
    g.setColour (textDim);
    g.setFont (titleFont (8.0f));
    g.drawText (label.toUpperCase(), textArea.removeFromTop (12), juce::Justification::centred, false);

    juce::String valueText = formatKnobValue (id, getValue(), getRange());

    g.setColour (text);
    g.setFont (mono (9.0f));
    g.drawText (valueText, textArea, juce::Justification::centred, false);
}

//==============================================================================
void Meter::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    const float h = (b.getHeight() - 3.0f) * 0.5f;
    auto rowL = b.withHeight (h);
    auto rowR = b.withTrimmedTop (h + 3.0f).withHeight (h);

    auto drawRow = [&g] (juce::Rectangle<float> r, float level)
    {
        const int segments = 20;
        const float gap = 1.0f;
        const float w = (r.getWidth() - gap * (segments - 1)) / (float) segments;
        const float db = juce::Decibels::gainToDecibels (juce::jmax (1.0e-6f, level));
        const float t = juce::jlimit (0.0f, 1.0f, (db + 60.0f) / 60.0f);
        const int lit = (int) std::round (t * segments);

        for (int i = 0; i < segments; ++i)
        {
            auto seg = juce::Rectangle<float> (r.getX() + i * (w + gap), r.getY(), w, r.getHeight());
            g.setColour (line.withAlpha (0.5f));
            g.fillRect (seg);
            if (i < lit)
            {
                const float frac = (float) i / (float) (segments - 1);
                g.setColour (frac > 0.88f ? danger : (frac > 0.68f ? warn : ok));
                g.fillRect (seg);
            }
        }
    };

    drawRow (rowL, left);
    drawRow (rowR, right);
}

//==============================================================================
ModularLnf::ModularLnf() : LookAndFeel_V4 (getDarkColourScheme())
{
    setColour (juce::PopupMenu::backgroundColourId, panelAlt);
    setColour (juce::PopupMenu::textColourId, text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, ice.withAlpha (0.18f));
    setColour (juce::PopupMenu::highlightedTextColourId, ice);

    setColour (juce::ComboBox::backgroundColourId, inset);
    setColour (juce::ComboBox::outlineColourId, line);
    setColour (juce::ComboBox::textColourId, text);
    setColour (juce::ComboBox::arrowColourId, ice);
    setColour (juce::ComboBox::focusedOutlineColourId, ice);

    setColour (juce::TextButton::buttonColourId, panelAlt);
    setColour (juce::TextButton::buttonOnColourId, ice.withAlpha (0.20f));
    setColour (juce::TextButton::textColourOffId, text);
    setColour (juce::TextButton::textColourOnId, ice);

    setColour (juce::Slider::thumbColourId, ice);
    setColour (juce::Slider::trackColourId, ice.withAlpha (0.45f));
    setColour (juce::Slider::backgroundColourId, inset);
    setColour (juce::Label::textColourId, text);
    setColour (juce::TextEditor::backgroundColourId, inset);
    setColour (juce::TextEditor::textColourId, text);
    setColour (juce::TextEditor::outlineColourId, line);
    setColour (juce::TextEditor::focusedOutlineColourId, ice);
    setColour (juce::ListBox::backgroundColourId, inset);
    setColour (juce::ListBox::outlineColourId, line);
}

void ModularLnf::drawButtonBackground (juce::Graphics& g, juce::Button& button,
                                       const juce::Colour& background,
                                       bool highlighted, bool down)
{
    if (background.isTransparent())
        return;

    auto b = button.getLocalBounds().toFloat().reduced (0.5f);
    auto fill = down ? background.brighter (0.14f)
                     : (highlighted ? background.brighter (0.07f) : background);

    g.setColour (fill);
    g.fillRoundedRectangle (b, 6.0f);
    g.setColour (line);
    g.drawRoundedRectangle (b, 6.0f, 1.0f);

    if (button.getToggleState())
    {
        g.setColour (ice);
        g.fillRoundedRectangle (b.getX() + 5.0f, b.getBottom() - 3.0f, b.getWidth() - 10.0f, 2.0f, 1.0f);
    }
}

void ModularLnf::drawComboBox (juce::Graphics& g, int width, int height, bool,
                               int, int, int, int, juce::ComboBox& box)
{
    auto b = juce::Rectangle<float> (0.0f, 0.0f, (float) width, (float) height).reduced (0.5f);
    g.setColour (inset);
    g.fillRoundedRectangle (b, 6.0f);
    g.setColour (box.hasKeyboardFocus (true) ? ice.withAlpha (0.7f) : line);
    g.drawRoundedRectangle (b, 6.0f, 1.0f);

    g.setColour (ice.withAlpha (0.9f));
    g.fillRoundedRectangle (b.getX() + 4.0f, b.getY() + 5.0f, 2.0f, b.getHeight() - 10.0f, 1.0f);

    juce::Path arrow;
    const float ax = b.getRight() - 13.0f;
    const float ay = b.getCentreY() - 1.0f;
    arrow.addTriangle (ax - 4.0f, ay - 2.0f, ax + 4.0f, ay - 2.0f, ax, ay + 3.0f);
    g.setColour (ice);
    g.fillPath (arrow);
}

void ModularLnf::drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height,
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
    auto track = b.withSizeKeepingCentre (b.getWidth(), 4.0f);

    g.setColour (inset);
    g.fillRoundedRectangle (track, 2.0f);
    g.setColour (line);
    g.drawRoundedRectangle (track, 2.0f, 1.0f);

    const float t = juce::jlimit (0.0f, 1.0f, (sliderPos - (float) x) / juce::jmax (1.0f, (float) width));

    if (slider.isEnabled())
    {
        float startT = 0.0f;
        float endT = t;

        if (slider.getMinimum() < 0.0)
        {
            const float zero = (float) ((0.0 - slider.getMinimum())
                                        / juce::jmax (1.0e-6, slider.getMaximum() - slider.getMinimum()));
            startT = juce::jmin (zero, t);
            endT = juce::jmax (zero, t);
        }

        g.setColour (ice.withAlpha (0.55f));
        g.fillRoundedRectangle (track.withTrimmedLeft (track.getWidth() * startT)
                                     .withWidth (track.getWidth() * (endT - startT)), 2.0f);
    }

    auto thumb = juce::Rectangle<float> (4.0f, 13.0f)
                     .withCentre ({ juce::jlimit (b.getX() + 2.0f, b.getRight() - 2.0f, sliderPos),
                                    b.getCentreY() });
    g.setColour (slider.isEnabled() ? ice : lineStrong);
    g.fillRoundedRectangle (thumb, 2.0f);
}

} // namespace acna::modular::theme
