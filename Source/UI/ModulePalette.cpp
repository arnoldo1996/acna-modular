#include "UI/ModulePalette.h"
#include "UI/Theme.h"

namespace acna::modular
{

ModulePalette::ModulePalette()
{
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

static int rowsPerColumn()
{
    return (int) ((availableNodeTypes().size() + 1) / 2);
}

juce::Rectangle<int> ModulePalette::rowBounds (int i) const
{
    const int rows = rowsPerColumn();
    const int col = i / rows;
    const int row = i % rows;
    const int cw = (getWidth() - 1) / 2;
    return { col * cw, 30 + row * 20, cw - 3, 19 };
}

int ModulePalette::rowAt (juce::Point<int> p) const
{
    const int n = (int) availableNodeTypes().size();
    for (int i = 0; i < n; ++i)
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
    g.fillRect (0, 0, getWidth() - 1, 22);
    g.setColour (theme::paper);
    g.setFont (theme::titleFont (7.5f));
    g.drawText ("ADD MODULE", 7, 0, getWidth() - 14, 22, juce::Justification::centredLeft, false);

    const auto types = availableNodeTypes();

    for (int i = 0; i < (int) types.size(); ++i)
    {
        const auto row = rowBounds (i);
        const auto type = types[(size_t) i];
        const auto cluster = theme::clusterColour ((int) clusterOf (type));

        if (i == hover)
        {
            g.setColour (theme::line);
            g.fillRect (row);
        }

        g.setColour (cluster);
        g.fillRect (row.getX(), row.getY(), 3, row.getHeight());

        g.setColour (theme::ink);
        g.setFont (theme::font (7.0f));
        g.drawText ("+", row.getX() + 6, row.getY(), 10, row.getHeight(),
                    juce::Justification::centredLeft, false);
        g.setFont (theme::font (7.6f, true));
        g.drawText (nodeSpec (type).name, row.getX() + 17, row.getY(), row.getWidth() - 48, row.getHeight(),
                    juce::Justification::centredLeft, false);
        g.setColour (theme::muted);
        g.setFont (theme::font (6.2f));
        g.drawText (nodeSpec (type).code, row.getRight() - 28, row.getY(), 26, row.getHeight(),
                    juce::Justification::centredRight, false);
    }

    const int legendY = 30 + rowsPerColumn() * 20 + 10;
    g.setColour (theme::line);
    g.fillRect (6, legendY - 5, getWidth() - 12, 1);

    static const char* names[5] = { "SRC", "SHP", "MOD", "FX", "UTL" };
    for (int i = 0; i < 5; ++i)
    {
        g.setColour (theme::clusterColour (i));
        g.fillRect (8, legendY + i * 13, 8, 8);
        g.setColour (theme::muted);
        g.setFont (theme::font (6.5f));
        g.drawText (names[i], 22, legendY + i * 13 - 2, 60, 12,
                    juce::Justification::centredLeft, false);
    }

    g.setColour (theme::muted);
    g.setFont (theme::font (6.2f));
    g.drawFittedText ("DRAG OUT → IN\nRIGHT-CLICK ADDS\nDEL REMOVES",
                      getWidth() / 2 + 6, legendY - 2, getWidth() / 2 - 12, 42,
                      juce::Justification::topLeft, 3);
}

void ModulePalette::mouseDown (const juce::MouseEvent& e)
{
    const int row = rowAt (e.getPosition());
    if (row >= 0 && onAdd)
        onAdd (availableNodeTypes()[(size_t) row]);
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
