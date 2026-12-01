#include "UI/PatchCanvas.h"
#include "UI/Theme.h"
#include <juce_audio_formats/juce_audio_formats.h>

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

static bool portsMatch (const Patch& patch, int a, int ap, bool aOut, int b, int bp, bool bOut)
{
    const auto* na = patch.findNode (a);
    const auto* nb = patch.findNode (b);
    if (na == nullptr || nb == nullptr) return false;
    const auto& sa = nodeSpec (na->type);
    const auto& sb = nodeSpec (nb->type);
    const auto& pa = aOut ? sa.outputs : sa.inputs;
    const auto& pb = bOut ? sb.outputs : sb.inputs;
    if (ap < 0 || ap >= (int) pa.size() || bp < 0 || bp >= (int) pb.size()) return false;
    return pa[(size_t) ap].audio == pb[(size_t) bp].audio;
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

int PatchCanvas::visualHeight (NodeType type) const
{
    switch (type)
    {
        case NodeType::adsr:
        case NodeType::sampler: return 58;
        case NodeType::lfo: return 34;
        case NodeType::vco:
        case NodeType::abyss:
        case NodeType::fracture:
        case NodeType::mutant:
        case NodeType::subcore: return 30;
        case NodeType::vcf:
        case NodeType::hydra: return 36;
        default: return 0;
    }
}

juce::Rectangle<float> PatchCanvas::visualRect (const PatchNode& n) const
{
    const auto r = nodeRect (n);
    const auto& spec = nodeSpec (n.type);
    const int maxPorts = juce::jmax ((int) spec.inputs.size(), (int) spec.outputs.size());
    return { r.getX() + 8.0f, r.getY() + 30.0f + maxPorts * 16.0f + 4.0f,
             r.getWidth() - 16.0f, (float) visualHeight (n.type) };
}

juce::Rectangle<float> PatchCanvas::sampleButtonRect (const PatchNode& n) const
{
    auto v = visualRect (n);
    return { v.getRight() - 46.0f, v.getBottom() - 14.0f, 44.0f, 13.0f };
}

std::vector<float> PatchCanvas::getPeaks (const juce::String& path)
{
    if (path.isEmpty()) return {};
    auto it = sampleCache.find (path);
    if (it != sampleCache.end()) return it->second;

    std::vector<float> peaks;
    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    auto file = juce::File (path);
    if (file.existsAsFile())
    {
        if (auto reader = std::unique_ptr<juce::AudioFormatReader> (formats.createReaderFor (file)))
        {
            const int n = (int) reader->lengthInSamples;
            juce::AudioBuffer<float> buffer ((int) juce::jmax (1u, reader->numChannels), juce::jmax (1, n));
            reader->read (&buffer, 0, n, 0, true, true);
            const int buckets = 160;
            peaks.resize ((size_t) buckets, 0.0f);
            for (int i = 0; i < buckets; ++i)
            {
                const int a = (int) ((double) i / buckets * n);
                const int b = (int) ((double) (i + 1) / buckets * n);
                float peak = 0.0f;
                for (int j = a; j < b; ++j)
                    for (int c = 0; c < buffer.getNumChannels(); ++c)
                        peak = juce::jmax (peak, std::abs (buffer.getSample (c, j)));
                peaks[(size_t) i] = peak;
            }
        }
    }

    sampleCache[path] = peaks;
    return peaks;
}

juce::Rectangle<float> PatchCanvas::nodeRect (const PatchNode& n) const
{
    const auto& spec = nodeSpec (n.type);
    const int maxPorts = juce::jmax ((int) spec.inputs.size(), (int) spec.outputs.size());
    const float h = 30.0f + maxPorts * 16.0f + spec.params.size() * 19.0f
                    + visualHeight (n.type) + 8.0f;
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
        const float y0 = n.y + 30.0f + maxPorts * 16.0f + visualHeight (n.type) + 6.0f;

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

    // inline visual display
    const auto vis = visualRect (n);
    if (! vis.isEmpty())
    {
        g.setColour (theme::paper);
        g.fillRect (vis);
        g.setColour (theme::line);
        g.drawRect (vis, 1.0f);

        if (n.type == NodeType::adsr)
        {
            const auto accent = theme::clusterColour ((int) NodeCluster::mod);
            const float aW = vis.getWidth() * (0.08f + n.params[0] * 0.22f);
            const float dW = vis.getWidth() * (0.08f + n.params[1] * 0.18f);
            const float rW = vis.getWidth() * (0.08f + n.params[3] * 0.18f);
            const float sY = vis.getBottom() - (vis.getHeight() - 8.0f) * n.params[2];

            juce::Path env;
            env.startNewSubPath (vis.getX() + 2.0f, vis.getBottom() - 2.0f);
            env.lineTo (vis.getX() + 2.0f + aW, vis.getY() + 3.0f);
            env.lineTo (vis.getX() + 2.0f + aW + dW, sY);
            env.lineTo (vis.getRight() - rW, sY);
            env.lineTo (vis.getRight() - 2.0f, vis.getBottom() - 2.0f);
            g.setColour (accent.withAlpha (0.35f));
            g.strokePath (env, juce::PathStrokeType (3.0f));
            g.setColour (accent);
            g.strokePath (env, juce::PathStrokeType (1.4f));

            auto handle = [&g, &accent] (juce::Point<float> pt)
            {
                g.setColour (theme::paper);
                g.fillEllipse (pt.x - 3.0f, pt.y - 3.0f, 6.0f, 6.0f);
                g.setColour (accent);
                g.drawEllipse (pt.x - 3.0f, pt.y - 3.0f, 6.0f, 6.0f, 1.3f);
            };
            handle ({ vis.getX() + 2.0f + aW, vis.getY() + 3.0f });
            handle ({ vis.getX() + 2.0f + aW + dW, sY });
            handle ({ vis.getRight() - rW, sY });
        }
        else if (n.type == NodeType::lfo)
        {
            const auto accent = theme::clusterColour ((int) NodeCluster::mod);
            const int shape = juce::jlimit (0, 4, (int) std::floor (n.params[1] * 5.0f));
            juce::Path pth;
            for (int i = 0; i <= 64; ++i)
            {
                const float u = (float) i / 64.0f;
                float v = 0.0f;
                if (shape == 0) v = std::sin (u * juce::MathConstants<float>::twoPi);
                else if (shape == 1) v = 1.0f - 4.0f * std::abs (u - 0.5f);
                else if (shape == 2) v = 2.0f * u - 1.0f;
                else if (shape == 3) v = u < 0.5f ? 1.0f : -1.0f;
                else v = std::sin (u * 37.0f) > 0.0f ? 1.0f : -1.0f;
                const float x = vis.getX() + u * vis.getWidth();
                const float y = vis.getCentreY() - v * (vis.getHeight() * 0.38f);
                if (i == 0) pth.startNewSubPath (x, y); else pth.lineTo (x, y);
            }
            g.setColour (accent);
            g.strokePath (pth, juce::PathStrokeType (1.3f));
        }
        else if (n.type == NodeType::vco || n.type == NodeType::abyss
                 || n.type == NodeType::fracture || n.type == NodeType::mutant
                 || n.type == NodeType::subcore)
        {
            const auto accent = theme::clusterColour ((int) NodeCluster::source);
            int wave = 1;
            if (n.type == NodeType::vco) wave = juce::jlimit (0, 3, (int) std::floor (n.params[0] * 4.0f));
            else if (n.type == NodeType::subcore) wave = juce::jlimit (0, 2, (int) std::floor (n.params[1] * 3.0f));
            else if (n.type == NodeType::fracture) wave = 0;
            else if (n.type == NodeType::abyss) wave = n.params[0] < 0.5f ? 0 : 1;

            juce::Path pth;
            for (int i = 0; i <= 64; ++i)
            {
                const float u = (float) i / 64.0f;
                const float ph = std::fmod (u * 2.0f, 1.0f);
                float v = 0.0f;
                if (wave == 0) v = std::sin (ph * juce::MathConstants<float>::twoPi);
                else if (wave == 1) v = 2.0f * ph - 1.0f;
                else if (wave == 2) v = ph < 0.5f ? 1.0f : -1.0f;
                else v = 1.0f - 4.0f * std::abs (ph - 0.5f);
                const float x = vis.getX() + u * vis.getWidth();
                const float y = vis.getCentreY() - v * (vis.getHeight() * 0.38f);
                if (i == 0) pth.startNewSubPath (x, y); else pth.lineTo (x, y);
            }
            g.setColour (accent);
            g.strokePath (pth, juce::PathStrokeType (1.3f));
        }
        else if (n.type == NodeType::vcf)
        {
            const auto accent = theme::clusterColour ((int) NodeCluster::shape);
            const int mode = juce::jlimit (0, 2, (int) std::floor (n.params[0] * 3.0f));
            const float cutoff = std::pow (n.params[1], 2.2f);
            juce::Path pth;
            for (int i = 0; i <= 64; ++i)
            {
                const float u = (float) i / 64.0f;
                float v = 0.0f;
                if (mode == 0) v = u < cutoff ? 1.0f : juce::jmax (0.0f, 1.0f - (u - cutoff) / 0.18f);
                else if (mode == 1) v = u > cutoff ? 1.0f : juce::jmax (0.0f, 1.0f - (cutoff - u) / 0.18f);
                else v = juce::jmax (0.0f, 1.0f - std::abs (u - cutoff) / 0.14f);
                const float x = vis.getX() + u * vis.getWidth();
                const float y = vis.getBottom() - 2.0f - v * (vis.getHeight() - 5.0f);
                if (i == 0) pth.startNewSubPath (x, y); else pth.lineTo (x, y);
            }
            g.setColour (accent);
            g.strokePath (pth, juce::PathStrokeType (1.3f));
        }
        else if (n.type == NodeType::hydra)
        {
            const auto accent = theme::clusterColour ((int) NodeCluster::shape);
            for (int i = 0; i < 3; ++i)
            {
                const float x = vis.getX() + 4.0f + i * (vis.getWidth() - 8.0f) / 3.0f;
                const float h = (vis.getHeight() - 8.0f) * n.params[i];
                g.setColour (accent.withAlpha (0.25f + 0.25f * n.params[i]));
                g.fillRect (x + 2.0f, vis.getBottom() - 3.0f - h, (vis.getWidth() - 8.0f) / 3.0f - 6.0f, h);
                g.setColour (accent);
                g.drawRect (x + 2.0f, vis.getBottom() - 3.0f - h, (vis.getWidth() - 8.0f) / 3.0f - 6.0f, h, 1.0f);
            }
        }
        else if (n.type == NodeType::sampler)
        {
            const auto accent = theme::clusterColour ((int) NodeCluster::source);
            auto peaks = getPeaks (n.samplePath);
            if (peaks.empty())
            {
                g.setColour (theme::muted);
                g.setFont (theme::font (7.0f));
                g.drawText ("CLICK TO LOAD SAMPLE", vis.toNearestInt(),
                            juce::Justification::centred, false);
            }
            else
            {
                const float w = vis.getWidth() - 4.0f;
                for (int i = 0; i < (int) peaks.size(); ++i)
                {
                    const float x = vis.getX() + 2.0f + w * (float) i / (float) peaks.size();
                    const float h = juce::jmax (1.0f, peaks[(size_t) i] * (vis.getHeight() - 4.0f));
                    g.setColour (accent.withAlpha (0.85f));
                    g.fillRect (x, vis.getCentreY() - h * 0.5f, juce::jmax (1.0f, w / peaks.size() - 0.5f), h);
                }
                g.setColour (theme::ink);
                g.fillRect (vis.getX() + vis.getWidth() * n.params[0], vis.getY(), 1.0f, vis.getHeight());
                g.fillRect (vis.getX() + vis.getWidth() * n.params[1], vis.getY(), 1.0f, vis.getHeight());
            }

            auto btn = sampleButtonRect (n);
            g.setColour (theme::paper);
            g.fillRect (btn);
            g.setColour (accent);
            g.drawRect (btn, 1.0f);
            g.setColour (theme::ink);
            g.setFont (theme::font (6.0f));
            g.drawText ("LOAD", btn.toNearestInt(), juce::Justification::centred, false);
        }
    }

    // controls
    const float y0 = r.getY() + 30.0f + maxPorts * 16.0f + visualHeight (n.type) + 6.0f;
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

    // strong patch-assist highlights
    auto highlight = [this, &g] (int srcNode, int srcPort, bool srcOut)
    {
        for (const auto& n : patch.nodes)
        {
            const auto& spec = nodeSpec (n.type);
            const auto& ports = srcOut ? spec.inputs : spec.outputs;
            for (int i = 0; i < (int) ports.size(); ++i)
            {
                const bool match = srcOut
                    ? portsMatch (patch, srcNode, srcPort, true, n.id, i, false)
                    : portsMatch (patch, n.id, i, true, srcNode, srcPort, false);
                if (! match) continue;
                const auto p = portPos (n, i, srcOut);
                g.setColour (theme::selected);
                g.drawEllipse (p.x - 8.0f, p.y - 8.0f, 16.0f, 16.0f, 2.0f);
                g.setColour (theme::selected.withAlpha (0.8f));
                g.drawLine (p.x - 3.0f, p.y, p.x + 3.0f, p.y, 1.0f);
                g.drawLine (p.x, p.y - 3.0f, p.x, p.y + 3.0f, 1.0f);

                if (cableDragging && srcOut)
                {
                    if (const auto* src = patch.findNode (srcNode))
                    {
                        const auto a = portPos (*src, srcPort, false);
                        g.setColour (theme::selected.withAlpha (0.28f));
                        g.drawLine (a.x, a.y, p.x, p.y, 1.0f);
                    }
                }
            }
        }
    };

    if (cableDragging)
    {
        if (const auto* n = patch.findNode (cableNode))
        {
            const auto p = portPos (*n, cablePort, false);
            g.setColour (theme::selected);
            g.drawEllipse (p.x - 9.0f, p.y - 9.0f, 18.0f, 18.0f, 2.0f);
            highlight (cableNode, cablePort, true);
        }
    }
    else if (hoverNode >= 0)
    {
        highlight (hoverNode, hoverPort, ! hoverInput);
    }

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
void PatchCanvas::mouseMove (const juce::MouseEvent& e)
{
    const auto pos = e.position;

    if (cableDragging)
    {
        cablePoint = pos;
        int nodeId = -1, port = -1;
        bool input = false;
        if (portAt (pos, nodeId, port, input) >= 0)
        {
            hoverNode = nodeId;
            hoverPort = port;
            hoverInput = input;
            if (input)
            {
                if (const auto* n = patch.findNode (nodeId))
                {
                    const auto& spec = nodeSpec (n->type);
                    const bool ok = portsMatch (patch, cableNode, cablePort, true, nodeId, port, false);
                    setStatus (ok ? "PATCH ASSIST  ·  RELEASE TO CONNECT  ·  "
                                    + juce::String (spec.inputs[(size_t) port].name)
                                  : "PATCH ASSIST  ·  WRONG SIGNAL TYPE");
                }
            }
        }
        else
        {
            hoverNode = hoverPort = -1;
        }
        repaint();
        return;
    }

    int nodeId = -1, port = -1;
    bool input = false;
    if (portAt (pos, nodeId, port, input) >= 0)
    {
        hoverNode = nodeId;
        hoverPort = port;
        hoverInput = input;
        if (const auto* n = patch.findNode (nodeId))
        {
            const auto& spec = nodeSpec (n->type);
            const auto& ports = input ? spec.inputs : spec.outputs;
            setStatus (juce::String (n->type == NodeType::sampler ? "SAMPLER" : spec.name) + "  ·  "
                       + juce::String (ports[(size_t) port].name) + "  ·  "
                       + (ports[(size_t) port].audio ? "AUDIO" : "CV")
                       + (input ? " INPUT" : " OUTPUT"));
        }
        repaint();
    }
    else if (hoverNode >= 0)
    {
        hoverNode = hoverPort = -1;
        repaint();
    }
}

void PatchCanvas::mouseExit (const juce::MouseEvent&)
{
    if (! cableDragging)
    {
        hoverNode = hoverPort = -1;
        repaint();
    }
}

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

    const int hitNode = nodeAt (pos);
    if (hitNode >= 0)
    {
        if (const auto* n = patch.findNode (hitNode))
        {
            const auto vis = visualRect (*n);

            if (n->type == NodeType::sampler && vis.contains (pos))
            {
                selectedNode = hitNode;
                auto chooser = std::make_shared<juce::FileChooser> (
                    "Load sample", juce::File(), "*.wav;*.aif;*.aiff;*.flac;*.ogg");
                chooser->launchAsync (juce::FileBrowserComponent::openMode
                                        | juce::FileBrowserComponent::canSelectFiles,
                    [this, hitNode, chooser] (const juce::FileChooser& fc)
                    {
                        const auto file = fc.getResult();
                        if (! file.existsAsFile()) return;
                        if (auto* edit = patch.findNode (hitNode))
                        {
                            edit->samplePath = file.getFullPathName();
                            sampleCache.erase (edit->samplePath);
                            commit();
                            repaint();
                        }
                    });
                return;
            }

            if (n->type == NodeType::adsr && vis.contains (pos))
            {
                selectedNode = hitNode;
                envNode = hitNode;
                const float u = juce::jlimit (0.0f, 1.0f, (pos.x - vis.getX()) / vis.getWidth());
                envParam = u < 0.3f ? 0 : (u < 0.5f ? 1 : (u < 0.8f ? 2 : 3));
                if (auto* edit = patch.findNode (hitNode))
                {
                    if (envParam == 0) edit->params[0] = juce::jlimit (0.0f, 1.0f, u / 0.3f);
                    else if (envParam == 1) edit->params[1] = juce::jlimit (0.0f, 1.0f, (u - 0.3f) / 0.2f);
                    else if (envParam == 2) edit->params[2] = juce::jlimit (0.0f, 1.0f,
                        (vis.getBottom() - pos.y) / vis.getHeight());
                    else edit->params[3] = juce::jlimit (0.0f, 1.0f, (u - 0.8f) / 0.2f);
                }
                repaint();
                return;
            }
        }
    }

    if (portAt (pos, nodeId, port, input) >= 0 && ! input)
    {
        cableDragging = true;
        cableNode = nodeId;
        cablePort = port;
        cablePoint = pos;
        setStatus ("PATCH ASSIST  ·  DRAG TO A MATCHING INPUT");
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

    if (envNode >= 0)
    {
        if (auto* n = patch.findNode (envNode))
        {
            const auto vis = visualRect (*n);
            const float u = juce::jlimit (0.0f, 1.0f, (pos.x - vis.getX()) / vis.getWidth());
            if (envParam == 0) n->params[0] = juce::jlimit (0.0f, 1.0f, u / 0.3f);
            else if (envParam == 1) n->params[1] = juce::jlimit (0.0f, 1.0f, (u - 0.3f) / 0.2f);
            else if (envParam == 2) n->params[2] = juce::jlimit (0.0f, 1.0f,
                (vis.getBottom() - pos.y) / vis.getHeight());
            else n->params[3] = juce::jlimit (0.0f, 1.0f, (u - 0.8f) / 0.2f);
            repaint();
        }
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
        hoverNode = hoverPort = -1;
        commit();
    }
    else if (dragNode >= 0 || controlNode >= 0 || envNode >= 0)
    {
        dragNode = -1;
        controlNode = controlParam = -1;
        envNode = envParam = -1;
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
