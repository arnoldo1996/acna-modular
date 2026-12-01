#include "UI/ModulePalette.h"
#include "UI/Theme.h"

namespace acna::modular
{

ModulePalette::ModulePalette()
{
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

juce::Rectangle<int> ModulePalette::rowBounds (int i) const
{
    return { 0, 32 + i * 20, getWidth() - 1, 20 };
}

int ModulePalette::rowAt (juce::Point<int> p) const
{
    for (int i = 0; i < kNumNodeTypes; ++i)
        if (rowBounds (i).contains (p))
            return i;
    return -1;
}

void ModulePalette::paint (juce::Graphics& g)
{
    g.fillAll (theme::paper);
    g.setColour (theme::ink);
    g.fillRect (getWidth() - 1, 0, 1, getHeight());

    g.setColour (theme::ink);
    g.fillRect (0, 0, getWidth() - 1, 24);
    g.setColour (theme::paper);
    g.setFont (theme::titleFont (8.0f));
    g.drawText ("ADD MODULE", 8, 0, getWidth() - 16, 24, juce::Justification::centredLeft, false);

    for (int i = 0; i < kNumNodeTypes; ++i)
    {
        const auto row = rowBounds (i);
        if (i == hover)
        {
            g.setColour (theme::line);
            g.fillRect (row);
        }

        const auto& spec = nodeSpec (nodeTypeFromIndex (i));
        g.setColour (theme::ink);
        g.setFont (theme::font (8.0f));
        g.drawText ("+", row.getX() + 7, row.getY(), 14, row.getHeight(),
                    juce::Justification::centredLeft, false);
        g.setFont (theme::font (8.5f, true));
        g.drawText (spec.name, row.getX() + 24, row.getY(), row.getWidth() - 60, row.getHeight(),
                    juce::Justification::centredLeft, false);
        g.setColour (theme::muted);
        g.setFont (theme::font (7.0f));
        g.drawText (spec.code, row.getRight() - 34, row.getY(), 28, row.getHeight(),
                    juce::Justification::centredRight, false);
    }

    g.setColour (theme::line);
    g.fillRect (8, 32 + kNumNodeTypes * 20 + 6, getWidth() - 16, 1);
    g.setColour (theme::muted);
    g.setFont (theme::font (6.5f));
    g.drawFittedText ("DRAG PORTS TO PATCH\nDEL REMOVES\nRIGHT-CLICK ADDS",
                      8, 32 + kNumNodeTypes * 20 + 12, getWidth() - 16, 40,
                      juce::Justification::topLeft, 3);
}

void ModulePalette::mouseDown (const juce::MouseEvent& e)
{
    const int row = rowAt (e.getPosition());
    if (row >= 0 && onAdd)
        onAdd (nodeTypeFromIndex (row));
}

void ModulePalette::mouseMove (const juce::MouseEvent& e)
{
    const int row = rowAt (e.getPosition());
    if (row != hover)
    {
        hover = row;
        repaint();
    }
}

void ModulePalette::mouseExit (const juce::MouseEvent&)
{
    hover = -1;
    repaint();
}

} // namespace acna::modular
