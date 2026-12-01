#include "UI/PatchCanvas.h"
#include "UI/Theme.h"

namespace acna::modular
{

static float expMap (float v, float lo, float hi)
{
    return lo * std::pow (hi / lo, juce::jlimit (0.0f, 1.0f, v));
}

static juce::Colour portColour (const PortSpec& p)
{
    if (p.audio) return theme::audio;
    if (juce::String (p.name) == "GATE") return theme::gate;
    return theme::cv;
}

static void drawClusterGlyph (juce::Graphics& g, juce::Point<float> c, NodeCluster cluster)
{
    const auto col = theme::clusterColour ((int) cluster);
    g.setColour (col);
    juce::Path p;

    switch (cluster)
    {
        case NodeCluster::source:
            p.startNewSubPath (c.x - 5.0f, c.y + 2.0f);
            p.cubicTo (c.x - 2.0f, c.y - 6.0f, c.x + 2.0f, c.y + 6.0f, c.x + 5.0f, c.y - 2.0f);
            g.strokePath (p, juce::PathStrokeType (1.4f));
            break;
        case NodeCluster::shape:
            p.startNewSubPath (c.x - 5.0f, c.y + 3.0f);
            p.lineTo (c.x, c.y - 4.0f);
            p.lineTo (c.x, c.y + 3.0f);
            p.lineTo (c.x + 5.0f, c.y - 4.0f);
            g.strokePath (p, juce::PathStrokeType (1.3f));
            break;
        case NodeCluster::mod:
            p.startNewSubPath (c.x - 5.0f, c.y + 3.0f);
            p.lineTo (c.x - 5.0f, c.y - 3.0f);
            p.lineTo (c.x - 1.0f, c.y - 3.0f);
            p.lineTo (c.x - 1.0f, c.y + 3.0f);
            p.lineTo (c.x + 3.0f, c.y + 3.0f);
            p.lineTo (c.x + 3.0f, c.y - 3.0f);
            g.strokePath (p, juce::PathStrokeType (1.2f));
            break;
        case NodeCluster::fx:
            g.drawEllipse (c.x - 4.0f, c.y - 4.0f, 8.0f, 8.0f, 1.2f);
            g.fillEllipse (c.x - 1.2f, c.y - 1.2f, 2.4f, 2.4f);
            break;
        default:
            g.drawRect (c.x - 4.0f, c.y - 4.0f, 8.0f, 8.0f, 1.2f);
            break;
    }
}

PatchCanvas::PatchCanvas()
{
    setWantsKeyboardFocus (true);
}

void PatchCanvas::setPatch (Patch p)
{
    patch = std::move (p);
    patch.rebuildOrder();
    selectedNode = -1;
    selectedCable = -1;
    repaint();
}

juce::Rectangle<float> PatchCanvas::nodeRect (const PatchNode& n) const
{
    const auto& spec = nodeSpec (n.type);
    const int maxPorts = juce::jmax ((int) spec.inputs.size(), (int) spec.outputs.size());
    const float h = 30.0f + maxPorts * 16.0f + spec.params.size() * 19.0f + 8.0f;
    return { n.x, n.y, (float) spec.width, h };
}

juce::Point<float> PatchCanvas::portPos (const PatchNode& n, int port, bool input) const
{
    const auto r = nodeRect (n);
    return { input ? r.getX() : r.getRight(), r.getY() + 30.0f + port * 16.0f };
}

int PatchCanvas::portAt (juce::Point<float> p, int& nodeId, int& port, bool& input) const
{
    for (int i = (int) patch.nodes.size() - 1; i >= 0; --i)
    {
        const auto& n = patch.nodes[(size_t) i];
        const auto& spec = nodeSpec (n.type);

        for (int k = 0; k < (int) spec.outputs.size(); ++k)
            if (p.getDistanceFrom (portPos (n, k, false)) < 8.0f)
            { nodeId = n.id; port = k; input = false; return i; }

        for (int k = 0; k < (int) spec.inputs.size(); ++k)
            if (p.getDistanceFrom (portPos (n, k, true)) < 8.0f)
            { nodeId = n.id; port = k; input = true; return i; }
    }
    return -1;
}

int PatchCanvas::nodeAt (juce::Point<float> p) const
{
    for (int i = (int) patch.nodes.size() - 1; i >= 0; --i)
        if (nodeRect (patch.nodes[(size_t) i]).contains (p))
            return patch.nodes[(size_t) i].id;
    return -1;
}

int PatchCanvas::controlAt (juce::Point<float> p, int& nodeId, int& param,
                            juce::Rectangle<float>& area) const
{
    for (int i = (int) patch.nodes.size() - 1; i >= 0; --i)
    {
        const auto& n = patch.nodes[(size_t) i];
        const auto& spec = nodeSpec (n.type);
        const int maxPorts = juce::jmax ((int) spec.inputs.size(), (int) spec.outputs.size());
        const float y0 = n.y + 30.0f + maxPorts * 16.0f + 6.0f;

        for (int k = 0; k < (int) spec.params.size(); ++k)
        {
            auto r = juce::Rectangle<float> (n.x + 8.0f, y0 + k * 19.0f,
                                             (float) spec.width - 16.0f, 17.0f);
            if (r.contains (p))
            {
                nodeId = n.id;
                param = k;
                area = r;
                return i;
            }
        }
    }
    return -1;
}

int PatchCanvas::cableAt (juce::Point<float> p) const
{
    for (int i = 0; i < (int) patch.connections.size(); ++i)
    {
        const auto& c = patch.connections[(size_t) i];
        const auto* a = patch.findNode (c.from);
        const auto* b = patch.findNode (c.to);
        if (a == nullptr || b == nullptr) continue;

        const auto pa = portPos (*a, c.fromPort, false);
        const auto pb = portPos (*b, c.toPort, true);
        const float dx = juce::jmax (40.0f, std::abs (pb.x - pa.x) * 0.5f);
        juce::Path path;
        path.startNewSubPath (pa);
        path.cubicTo (pa.x + dx, pa.y, pb.x - dx, pb.y, pb.x, pb.y);

        juce::Point<float> nearest;
        if (path.getNearestPoint (p, nearest) && nearest.getDistanceFrom (p) < 6.0f)
            return i;
    }
    return -1;
}

//==============================================================================
void PatchCanvas::drawCable (juce::Graphics& g, juce::Point<float> a, juce::Point<float> b,
                             juce::Colour colour, bool highlight)
{
    const float dx = juce::jmax (40.0f, std::abs (b.x - a.x) * 0.5f);
    juce::Path path;
    path.startNewSubPath (a);
    path.cubicTo (a.x + dx, a.y, b.x - dx, b.y, b.x, b.y);

    if (highlight)
    {
        g.setColour (theme::selected);
        g.strokePath (path, juce::PathStrokeType (5.0f));
    }

    g.setColour (colour);
    g.strokePath (path, juce::PathStrokeType (2.0f));
    theme::drawJack (g, a, 3.5f, colour, true);
    theme::drawJack (g, b, 3.5f, colour, true);
}

juce::String PatchCanvas::formatParam (NodeType type, int param, float v) const
{
    auto pct = [v] { return juce::String ((int) std::round (v * 100.0f)) + "%"; };
    auto secs = [v] (float lo) { return juce::String (expMap (v, lo, 5.0f), 3) + "s"; };

    switch (type)
    {
        case NodeType::key:
            return juce::String (v * 0.5f, 2) + "s";

        case NodeType::vco:
            if (param == 0) return discreteParamName (type, 0, v);
            if (param == 1) return juce::String ((v - 0.5f) * 48.0f, 1) + "st";
            if (param == 2) return juce::String ((v - 0.5f) * 200.0f, 0) + "c";
            return pct();

        case NodeType::noise:
            return pct();

        case NodeType::vcf:
            if (param == 0) return discreteParamName (type, 0, v);
            if (param == 1)
            {
                const float hz = expMap (v, 30.0f, 18000.0f);
                return hz >= 1000.0f ? juce::String (hz / 1000.0f, 2) + "k"
                                     : juce::String ((int) hz) + "Hz";
            }
            return pct();

        case NodeType::vca:
            return pct();

        case NodeType::adsr:
            if (param == 2) return pct();
            return secs (0.001f);

        case NodeType::lfo:
            if (param == 0) return juce::String (expMap (v, 0.02f, 30.0f), 2) + "Hz";
            if (param == 1) return discreteParamName (type, 1, v);
            return pct();

        case NodeType::att:
        {
            const int n = (int) std::round ((v * 2.0f - 1.0f) * 100.0f);
            return (n >= 0 ? "+" : "") + juce::String (n) + "%";
        }

        case NodeType::mix4:
            return pct();

        case NodeType::delay:
            if (param == 0) return juce::String (0.03f + v * 1.20f, 2) + "s";
            return pct();

        case NodeType::reverb:
            return pct();

        case NodeType::output:
            if (param == 1)
            {
                const int pan = (int) std::round ((v * 2.0f - 1.0f) * 100.0f);
                return pan == 0 ? juce::String ("C") : juce::String (std::abs (pan)) + (pan < 0 ? "L" : "R");
            }
            return pct();

        case NodeType::abyss:
        case NodeType::drive:
        case NodeType::crush:
        case NodeType::tape:
        case NodeType::chorus:
        case NodeType::phaser:
        case NodeType::flanger:
        case NodeType::resonator:
        case NodeType::comp:
            return pct();

        case NodeType::fracture:
            if (param == 1) return juce::String (0.5f + v * 7.5f, 2) + "x";
            return pct();

        case NodeType::mutant:
            if (param == 0) return juce::String (v * 0.6f, 2) + "st";
            return pct();

        case NodeType::subcore:
            if (param == 0) return juce::String ((v * 2.0f - 1.0f) * 2.0f, 1) + "oct";
            if (param == 1) return discreteParamName (type, 1, v);
            return pct();

        case NodeType::particle:
            if (param == 0) return juce::String (1.0f + v * 30.0f, 0) + "/s";
            if (param == 2) return juce::String ((v * 2.0f - 1.0f) * 12.0f, 1) + "st";
            return pct();

        case NodeType::freq:
            if (param == 0) return juce::String ((v * 2.0f - 1.0f) * 2000.0f, 0) + "Hz";
            return pct();

        case NodeType::pluck:
            return pct();

        case NodeType::samplehold:
            return pct();

        case NodeType::envf:
            if (param < 2) return juce::String (0.001f + v * 1.5f, 2) + "s";
            return pct();

        case NodeType::hydra:
            return pct();

        case NodeType::quant:
            if (param == 0) return discreteParamName (type, 0, v);
            return juce::String ((int) std::round (v * 11.0f)) + "st";

        case NodeType::input:
        case NodeType::mult:
            return {};
    }

    return pct();
}

void PatchCanvas::drawControl (juce::Graphics& g, const PatchNode& n, int param,
                               juce::Rectangle<float> area)
{
    const auto& spec = nodeSpec (n.type);
    const auto accent = theme::clusterColour ((int) clusterOf (n.type));
    const float v = juce::jlimit (0.0f, 1.0f, n.params[(size_t) param]);

    g.setColour (theme::ink);
    g.setFont (theme::font (7.0f));
    g.drawText (spec.params[(size_t) param], area.getX(), area.getY(), 56.0f, area.getHeight(),
                juce::Justification::centredLeft, false);

    if (isDiscreteParam (n.type, param))
    {
        auto box = area.withTrimmedLeft (58.0f);
        g.setColour (theme::paper);
        g.fillRect (box);
        g.setColour (accent);
        g.drawRect (box, 1.0f);
        g.setFont (theme::font (7.0f, true));
        g.drawText (formatParam (n.type, param, v), box.reduced (3.0f, 0.0f),
                    juce::Justification::centredLeft, false);
        return;
    }

    auto bar = area.withTrimmedLeft (58.0f).withTrimmedRight (46.0f).withSizeKeepingCentre (
        area.getWidth() - 104.0f, 5.0f);
    g.setColour (theme::line);
    g.fillRect (bar);
    g.setColour (theme::ink);
    g.fillRect (bar.withWidth (bar.getWidth() * v));
    g.setColour (theme::ink);
    g.fillRect (bar.getX() + bar.getWidth() * v - 1.0f, bar.getY() - 3.0f, 2.0f, 11.0f);

    g.setFont (theme::font (7.0f));
    g.drawText (formatParam (n.type, param, v),
                area.getRight() - 44.0f, area.getY(), 44.0f, area.getHeight(),
                juce::Justification::centredRight, false);
}

void PatchCanvas::drawNode (juce::Graphics& g, const PatchNode& n, bool isSelected)
{
    const auto r = nodeRect (n);
    const auto& spec = nodeSpec (n.type);
    const int maxPorts = juce::jmax ((int) spec.inputs.size(), (int) spec.outputs.size());

    const auto cluster = clusterOf (n.type);
    const auto accent = theme::clusterColour ((int) cluster);

    g.setColour (theme::paper);
    g.fillRect (r);
    g.setColour (theme::ink);
    g.drawRect (r, 1.0f);

    g.setColour (accent);
    g.fillRect (r.getX(), r.getY(), 5.0f, r.getHeight());

    if (isSelected)
    {
        g.setColour (theme::selected);
        g.fillRect (r.getX(), r.getY(), 5.0f, r.getHeight());
        g.setColour (theme::ink);
        g.drawRect (r, 2.0f);
    }

    g.setColour (theme::ink);
    g.fillRect (r.getX() + 5.0f, r.getY(), r.getWidth() - 5.0f, 20.0f);
    drawClusterGlyph (g, { r.getX() + 14.0f, r.getY() + 10.0f }, cluster);
    g.setColour (theme::paper);
    g.setFont (theme::titleFont (8.2f));
    g.drawText ("[" + juce::String (n.id).paddedLeft ('0', 2) + "] " + spec.name,
                r.getX() + 24.0f, r.getY(), r.getWidth() - 72.0f, 20.0f,
                juce::Justification::centredLeft, false);
    g.setFont (theme::font (6.5f));
    g.drawText (clusterCode (cluster), r.getX() + r.getWidth() - 36.0f, r.getY(), 28.0f, 20.0f,
                juce::Justification::centredRight, false);

    // ports
    for (int i = 0; i < (int) spec.inputs.size(); ++i)
    {
        const auto p = portPos (n, i, true);
        const auto col = portColour (spec.inputs[(size_t) i]);
        bool connected = false;
        for (const auto& c : patch.connections)
            if (c.to == n.id && c.toPort == i) connected = true;
        theme::drawJack (g, p, 4.5f, col, connected);
        g.setColour (theme::muted);
        g.setFont (theme::font (6.0f));
        g.drawText (spec.inputs[(size_t) i].name, r.getX() + 8.0f, p.y - 7.0f, 54.0f, 12.0f,
                    juce::Justification::centredLeft, false);
    }

    for (int i = 0; i < (int) spec.outputs.size(); ++i)
    {
        const auto p = portPos (n, i, false);
        const auto col = portColour (spec.outputs[(size_t) i]);
        bool connected = false;
        for (const auto& c : patch.connections)
            if (c.from == n.id && c.fromPort == i) connected = true;
        theme::drawJack (g, p, 4.5f, col, connected);
        g.setColour (theme::muted);
        g.setFont (theme::font (6.0f));
        g.drawText (spec.outputs[(size_t) i].name, r.getRight() - 62.0f, p.y - 7.0f, 54.0f, 12.0f,
                    juce::Justification::centredRight, false);
    }

    // controls
    const float y0 = r.getY() + 30.0f + maxPorts * 16.0f + 6.0f;
    for (int i = 0; i < (int) spec.params.size(); ++i)
        drawControl (g, n, i, { r.getX() + 8.0f, y0 + i * 19.0f, r.getWidth() - 16.0f, 17.0f });
}

//==============================================================================
void PatchCanvas::paint (juce::Graphics& g)
{
    g.fillAll (theme::canvas);

    g.setColour (theme::line.withAlpha (0.55f));
    for (int x = 0; x < getWidth(); x += 16)
        for (int y = 0; y < getHeight(); y += 16)
            g.fillRect (x, y, 1, 1);

    for (int i = 0; i < (int) patch.connections.size(); ++i)
    {
        const auto& c = patch.connections[(size_t) i];
        const auto* a = patch.findNode (c.from);
        const auto* b = patch.findNode (c.to);
        if (a == nullptr || b == nullptr) continue;

        const auto& outs = nodeSpec (a->type).outputs;
        if (c.fromPort < 0 || c.fromPort >= (int) outs.size()) continue;
        drawCable (g, portPos (*a, c.fromPort, false), portPos (*b, c.toPort, true),
                   portColour (outs[(size_t) c.fromPort]), i == selectedCable);
    }

    for (const auto& n : patch.nodes)
        drawNode (g, n, n.id == selectedNode);

    if (cableDragging)
    {
        if (const auto* n = patch.findNode (cableNode))
        {
            const auto& outs = nodeSpec (n->type).outputs;
            if (cablePort >= 0 && cablePort < (int) outs.size())
                drawCable (g, portPos (*n, cablePort, false), cablePoint,
                           portColour (outs[(size_t) cablePort]), false);
        }
    }

    if (patch.nodes.empty())
    {
        g.setColour (theme::muted);
        g.setFont (theme::titleFont (12.0f));
        g.drawText ("RIGHT-CLICK TO ADD A MODULE  ·  DRAG A PORT TO PATCH",
                    getLocalBounds().reduced (24), juce::Justification::centred, false);
    }
}

//==============================================================================
void PatchCanvas::addNode (NodeType type, juce::Point<int> at)
{
    if (patch.nodes.size() >= 24)
    {
        setStatus ("NODE LIMIT: 24");
        return;
    }

    if (at.isOrigin())
        at = { 60 + (int) patch.nodes.size() * 18, 60 + (int) patch.nodes.size() * 14 };

    const int id = patch.addNode (type, (float) at.x, (float) at.y);
    selectedNode = id;
    selectedCable = -1;
    commit();
    grabKeyboardFocus();
}

void PatchCanvas::commit()
{
    if (! patch.rebuildOrder())
    {
        setStatus ("REJECTED: PATCH WOULD CREATE A CYCLE");
        return;
    }

    if (onPatchChanged)
        onPatchChanged (patch);

    repaint();
}

void PatchCanvas::setStatus (const juce::String& s)
{
    if (onStatus)
        onStatus (s);
}

//==============================================================================
void PatchCanvas::mouseDown (const juce::MouseEvent& e)
{
    grabKeyboardFocus();
    const auto pos = e.position;

    int nodeId = -1, port = -1;
    bool input = false;

    if (e.mods.isPopupMenu())
    {
        const int cable = cableAt (pos);
        if (cable >= 0)
        {
            const auto c = patch.connections[(size_t) cable];
            patch.disconnect (c.from, c.fromPort, c.to, c.toPort);
            selectedCable = -1;
            commit();
            return;
        }

        const int id = nodeAt (pos);
        if (id >= 0)
        {
            juce::PopupMenu menu;
            menu.addItem (1, "Delete node");
            menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this),
                [this, id] (int result)
                {
                    if (result == 1)
                    {
                        patch.removeNode (id);
                        selectedNode = -1;
                        commit();
                    }
                });
            return;
        }

        juce::PopupMenu menu;
        for (auto type : availableNodeTypes())
            menu.addItem (100 + (int) type, nodeSpec (type).name);

        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this),
            [this, pos] (int result)
            {
                if (result >= 100)
                    addNode ((NodeType) (result - 100), pos.toInt());
            });
        return;
    }

    if (portAt (pos, nodeId, port, input) >= 0 && ! input)
    {
        cableDragging = true;
        cableNode = nodeId;
        cablePort = port;
        cablePoint = pos;
        repaint();
        return;
    }

    juce::Rectangle<float> area;
    if (controlAt (pos, nodeId, port, area) >= 0)
    {
        selectedNode = nodeId;
        selectedCable = -1;
        const auto* n = patch.findNode (nodeId);
        if (n == nullptr) return;

        if (isDiscreteParam (n->type, port))
        {
            const int count = discreteParamCount (n->type, port);
            const float v = n->params[(size_t) port];
            int idx = juce::jlimit (0, count - 1, (int) std::floor (v * count));
            idx = (idx + 1) % count;
            if (auto* edit = patch.findNode (nodeId))
                edit->params[(size_t) port] = (idx + 0.5f) / (float) count;
            commit();
            return;
        }

        controlNode = nodeId;
        controlParam = port;
        controlArea = area;
        const float v = juce::jlimit (0.0f, 1.0f, (pos.x - (area.getX() + 58.0f))
                                                 / juce::jmax (1.0f, area.getWidth() - 104.0f));
        if (auto* edit = patch.findNode (nodeId))
            edit->params[(size_t) port] = v;
        repaint();
        return;
    }

    if (const int id = nodeAt (pos); id >= 0)
    {
        selectedNode = id;
        selectedCable = -1;
        if (const auto* n = patch.findNode (id))
        {
            dragNode = id;
            dragOffset = pos - juce::Point<float> (n->x, n->y);
        }
        repaint();
        return;
    }

    const int cable = cableAt (pos);
    selectedCable = cable;
    selectedNode = -1;
    repaint();
}

void PatchCanvas::mouseDrag (const juce::MouseEvent& e)
{
    const auto pos = e.position;

    if (cableDragging)
    {
        cablePoint = pos;
        repaint();
        return;
    }

    if (dragNode >= 0)
    {
        if (auto* n = patch.findNode (dragNode))
        {
            const auto r = nodeRect (*n);
            n->x = juce::jlimit (0.0f, juce::jmax (0.0f, (float) getWidth() - r.getWidth()),
                                 pos.x - dragOffset.x);
            n->y = juce::jlimit (0.0f, juce::jmax (0.0f, (float) getHeight() - r.getHeight()),
                                 pos.y - dragOffset.y);
            repaint();
        }
        return;
    }

    if (controlNode >= 0)
    {
        const float v = juce::jlimit (0.0f, 1.0f,
            (pos.x - (controlArea.getX() + 58.0f)) / juce::jmax (1.0f, controlArea.getWidth() - 104.0f));
        if (auto* n = patch.findNode (controlNode))
            n->params[(size_t) controlParam] = v;
        repaint();
    }
}

void PatchCanvas::mouseUp (const juce::MouseEvent& e)
{
    const auto pos = e.position;

    if (cableDragging)
    {
        int nodeId = -1, port = -1;
        bool input = false;

        if (portAt (pos, nodeId, port, input) >= 0 && input)
        {
            if (patch.connect (cableNode, cablePort, nodeId, port))
                setStatus ("PATCHED  " + juce::String (patch.nodes.size()) + " NODES  ·  "
                           + juce::String (patch.connections.size()) + " CABLES");
            else
                setStatus ("REJECTED: TYPE MISMATCH OR CYCLE");
        }

        cableDragging = false;
        cableNode = cablePort = -1;
        commit();
    }
    else if (dragNode >= 0 || controlNode >= 0)
    {
        dragNode = -1;
        controlNode = controlParam = -1;
        commit();
    }
}

bool PatchCanvas::keyPressed (const juce::KeyPress& key)
{
    if (key.getKeyCode() == juce::KeyPress::deleteKey
        || key.getKeyCode() == juce::KeyPress::backspaceKey)
    {
        if (selectedNode >= 0)
        {
            patch.removeNode (selectedNode);
            selectedNode = -1;
            commit();
            return true;
        }

        if (selectedCable >= 0 && selectedCable < (int) patch.connections.size())
        {
            const auto c = patch.connections[(size_t) selectedCable];
            patch.disconnect (c.from, c.fromPort, c.to, c.toPort);
            selectedCable = -1;
            commit();
            return true;
        }
    }

    if (key.getKeyCode() == juce::KeyPress::escapeKey)
    {
        selectedNode = -1;
        selectedCable = -1;
        repaint();
        return true;
    }

    return false;
}

} // namespace acna::modular
