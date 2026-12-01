#include "DSP/Patch.h"

#include <algorithm>
#include <cmath>
#include <unordered_map>

namespace acna::modular
{

static const NodeSpec specs[] =
{
    { "KEY",    "KEY", {}, { { "PITCH", false }, { "GATE", false }, { "VEL", false } }, { "GLIDE" }, 190 },
    { "VCO",    "VCO", { { "PITCH", false }, { "FM", false } }, { { "OUT", true } },
      { "WAVE", "TUNE", "FINE", "LEVEL" }, 220 },
    { "NOISE",  "NOI", {}, { { "OUT", true } }, { "COLOR" }, 190 },
    { "VCF",    "VCF", { { "IN", true }, { "CUTOFF", false }, { "RES", false } }, { { "OUT", true } },
      { "MODE", "CUTOFF", "RES", "DRIVE" }, 220 },
    { "VCA",    "VCA", { { "IN", true }, { "CV", false } }, { { "OUT", true } },
      { "LEVEL", "CV AMT" }, 200 },
    { "ADSR",   "ENV", { { "GATE", false } }, { { "ENV", false } },
      { "A", "D", "S", "R" }, 200 },
    { "LFO",    "LFO", {}, { { "CV", false } }, { "RATE", "SHAPE", "DEPTH" }, 200 },
    { "ATT",    "ATT", { { "IN", false } }, { { "OUT", false } }, { "AMOUNT", "OFFSET" }, 190 },
    { "MIX 4",  "MIX", { { "A", true }, { "B", true }, { "C", true }, { "D", true } }, { { "OUT", true } },
      { "A", "B", "C", "D" }, 220 },
    { "DELAY",  "DLY", { { "IN", true } }, { { "OUT", true } }, { "TIME", "FEEDBACK", "MIX" }, 210 },
    { "REVERB", "REV", { { "IN", true } }, { { "OUT", true } }, { "SIZE", "DAMP", "MIX" }, 210 },
    { "OUTPUT", "OUT", { { "IN", true } }, {}, { "LEVEL", "PAN" }, 200 },
    { "ABYSS", "ABS", { { "PITCH", false }, { "FM", false } }, { { "OUT", true } },
      { "MORPH", "SUB", "NOISE", "LEVEL" }, 220 },
    { "FRACTURE", "FRC", { { "PITCH", false }, { "FM", false } }, { { "OUT", true } },
      { "FM DEPTH", "RATIO", "FEEDBACK", "LEVEL" }, 220 },
    { "MUTANT", "MUT", { { "PITCH", false } }, { { "OUT", true } },
      { "DETUNE", "SUB", "TONE", "LEVEL" }, 210 },
    { "SUBCORE", "SUB", { { "PITCH", false } }, { { "OUT", true } },
      { "OCTAVE", "WAVE", "LEVEL" }, 200 },
    { "DRIVE", "DRV", { { "IN", true } }, { { "OUT", true } },
      { "DRIVE", "TONE", "MIX" }, 200 },
    { "CRUSH", "CRS", { { "IN", true } }, { { "OUT", true } },
      { "BITS", "DOWN", "MIX" }, 200 },
    { "TAPE", "TAP", { { "IN", true } }, { { "OUT", true } },
      { "DRIVE", "TONE", "WOW", "MIX" }, 210 },
    { "CHORUS", "CHR", { { "IN", true } }, { { "OUT", true } },
      { "RATE", "DEPTH", "MIX" }, 200 },
    { "PHASER", "PHS", { { "IN", true } }, { { "OUT", true } },
      { "RATE", "DEPTH", "FEEDBACK", "MIX" }, 210 },
    { "FLANGER", "FLG", { { "IN", true } }, { { "OUT", true } },
      { "RATE", "DEPTH", "FEEDBACK", "MIX" }, 210 },
    { "RESONATOR", "RES", { { "IN", true } }, { { "OUT", true } },
      { "TUNE", "DECAY", "MIX" }, 210 },
    { "PARTICLE", "PRT", { { "IN", true } }, { { "OUT", true } },
      { "RATE", "SIZE", "PITCH", "MIX" }, 210 },
    { "COMP", "CMP", { { "IN", true } }, { { "OUT", true } },
      { "THRESH", "RATIO", "MAKEUP" }, 200 },
    { "INPUT", "IN", {}, { { "OUT", true } }, {}, 160 },
    { "FREQ", "FRQ", { { "IN", true } }, { { "OUT", true } },
      { "FREQ", "MIX" }, 200 },
    { "PLUCK", "PLK", { { "PITCH", false }, { "GATE", false } }, { { "OUT", true } },
      { "DECAY", "BRIGHT", "LEVEL" }, 210 },
    { "S&H", "S&H", { { "IN", false }, { "TRIG", false } }, { { "OUT", false } },
      { "SLEW" }, 190 },
    { "ENV F", "ENV", { { "IN", true } }, { { "OUT", false } },
      { "ATTACK", "RELEASE", "GAIN" }, 200 },
    { "MULT", "MUL", { { "IN", false } }, { { "A", false }, { "B", false }, { "C", false } }, {}, 160 },
    { "HYDRA", "HYD", { { "IN", true } }, { { "OUT", true } },
      { "LOW", "MID", "HIGH", "MIX" }, 210 },
    { "QUANT", "QNT", { { "IN", false } }, { { "OUT", false } },
      { "SCALE", "ROOT" }, 200 },
    { "SAMPLER", "SMP", { { "PITCH", false }, { "GATE", false } }, { { "OUT", true } },
      { "START", "END", "PITCH", "LOOP" }, 240 },
};

NodeCluster clusterOf (NodeType type)
{
    switch (type)
    {
        case NodeType::key:
        case NodeType::vco:
        case NodeType::noise:
        case NodeType::abyss:
        case NodeType::fracture:
        case NodeType::mutant:
        case NodeType::subcore:
        case NodeType::pluck:
        case NodeType::input:
        case NodeType::sampler:     return NodeCluster::source;
        case NodeType::vcf:
        case NodeType::drive:
        case NodeType::crush:
        case NodeType::tape:
        case NodeType::hydra:       return NodeCluster::shape;
        case NodeType::lfo:
        case NodeType::adsr:
        case NodeType::att:
        case NodeType::samplehold:
        case NodeType::envf:
        case NodeType::mult:
        case NodeType::quant:       return NodeCluster::mod;
        case NodeType::chorus:
        case NodeType::phaser:
        case NodeType::flanger:
        case NodeType::delay:
        case NodeType::reverb:
        case NodeType::resonator:
        case NodeType::particle:
        case NodeType::freq:
        case NodeType::comp:        return NodeCluster::fx;
        default:                    return NodeCluster::util;
    }
}

const char* clusterCode (NodeCluster c)
{
    switch (c)
    {
        case NodeCluster::source: return "SRC";
        case NodeCluster::shape:  return "SHP";
        case NodeCluster::mod:    return "MOD";
        case NodeCluster::fx:     return "FX";
        default:                  return "UTL";
    }
}

const NodeSpec& nodeSpec (NodeType type)
{
    return specs[juce::jlimit (0, kNumNodeTypes - 1, (int) type)];
}

const char* nodeTypeName (NodeType type) { return nodeSpec (type).name; }

NodeType nodeTypeFromIndex (int index)
{
    return (NodeType) juce::jlimit (0, kNumNodeTypes - 1, index);
}

bool isDiscreteParam (NodeType type, int paramIndex)
{
    if (type == NodeType::vco && paramIndex == 0) return true;
    if (type == NodeType::vcf && paramIndex == 0) return true;
    if (type == NodeType::lfo && paramIndex == 1) return true;
    if (type == NodeType::subcore && paramIndex == 1) return true;
    if (type == NodeType::quant && paramIndex == 0) return true;
    if (type == NodeType::sampler && paramIndex == 3) return true;
    return false;
}

int discreteParamCount (NodeType type, int paramIndex)
{
    if (type == NodeType::vco && paramIndex == 0) return 4;
    if (type == NodeType::vcf && paramIndex == 0) return 3;
    if (type == NodeType::lfo && paramIndex == 1) return 5;
    if (type == NodeType::subcore && paramIndex == 1) return 3;
    if (type == NodeType::quant && paramIndex == 0) return 4;
    if (type == NodeType::sampler && paramIndex == 3) return 2;
    return 0;
}

juce::String discreteParamName (NodeType type, int paramIndex, float normalised)
{
    if (type == NodeType::vco && paramIndex == 0)
    {
        static const char* names[] = { "SINE", "SAW", "SQUARE", "TRI" };
        return names[juce::jlimit (0, 3, (int) std::floor (normalised * 4.0f))];
    }

    if (type == NodeType::vcf && paramIndex == 0)
    {
        static const char* names[] = { "LP", "HP", "BP" };
        return names[juce::jlimit (0, 2, (int) std::floor (normalised * 3.0f))];
    }

    if (type == NodeType::lfo && paramIndex == 1)
    {
        static const char* names[] = { "SINE", "TRI", "SAW", "SQUARE", "RANDOM" };
        return names[juce::jlimit (0, 4, (int) std::floor (normalised * 5.0f))];
    }

    if (type == NodeType::subcore && paramIndex == 1)
    {
        static const char* names[] = { "SINE", "TRI", "SQUARE" };
        return names[juce::jlimit (0, 2, (int) std::floor (normalised * 3.0f))];
    }

    if (type == NodeType::quant && paramIndex == 0)
    {
        static const char* names[] = { "CHROMATIC", "MAJOR", "MINOR", "PENTA" };
        return names[juce::jlimit (0, 3, (int) std::floor (normalised * 4.0f))];
    }

    if (type == NodeType::sampler && paramIndex == 3)
        return normalised > 0.5f ? "LOOP" : "ONE SHOT";

    return {};
}

std::array<float, kMaxParams> defaultParams (NodeType type)
{
    std::array<float, kMaxParams> p {};
    switch (type)
    {
        case NodeType::key:    p[0] = 0.0f; break;
        case NodeType::vco:    p[0] = 0.125f; p[1] = 0.5f; p[2] = 0.5f; p[3] = 0.80f; break;
        case NodeType::noise:  p[0] = 0.50f; break;
        case NodeType::vcf:    p[0] = 0.10f; p[1] = 0.55f; p[2] = 0.20f; p[3] = 0.10f; break;
        case NodeType::vca:    p[0] = 0.80f; p[1] = 1.00f; break;
        case NodeType::adsr:   p[0] = 0.05f; p[1] = 0.30f; p[2] = 0.70f; p[3] = 0.30f; break;
        case NodeType::lfo:    p[0] = 0.35f; p[1] = 0.10f; p[2] = 0.50f; break;
        case NodeType::att:    p[0] = 1.00f; p[1] = 0.50f; break;
        case NodeType::mix4:   p[0] = p[1] = p[2] = p[3] = 0.50f; break;
        case NodeType::delay:  p[0] = 0.35f; p[1] = 0.35f; p[2] = 0.25f; break;
        case NodeType::reverb: p[0] = 0.50f; p[1] = 0.50f; p[2] = 0.30f; break;
        case NodeType::output: p[0] = 0.80f; p[1] = 0.50f; break;
        case NodeType::abyss:    p[0] = 0.30f; p[1] = 0.20f; p[2] = 0.10f; p[3] = 0.80f; break;
        case NodeType::fracture: p[0] = 0.30f; p[1] = 0.20f; p[2] = 0.20f; p[3] = 0.80f; break;
        case NodeType::mutant:   p[0] = 0.40f; p[1] = 0.30f; p[2] = 0.60f; p[3] = 0.70f; break;
        case NodeType::subcore:  p[0] = 0.50f; p[1] = 0.10f; p[2] = 0.70f; break;
        case NodeType::drive:    p[0] = 0.30f; p[1] = 0.60f; p[2] = 1.00f; break;
        case NodeType::crush:    p[0] = 0.30f; p[1] = 0.30f; p[2] = 1.00f; break;
        case NodeType::tape:     p[0] = 0.40f; p[1] = 0.50f; p[2] = 0.30f; p[3] = 1.00f; break;
        case NodeType::chorus:   p[0] = 0.40f; p[1] = 0.50f; p[2] = 0.40f; break;
        case NodeType::phaser:   p[0] = 0.30f; p[1] = 0.50f; p[2] = 0.30f; p[3] = 0.50f; break;
        case NodeType::flanger:  p[0] = 0.30f; p[1] = 0.50f; p[2] = 0.30f; p[3] = 0.40f; break;
        case NodeType::resonator:p[0] = 0.50f; p[1] = 0.40f; p[2] = 0.40f; break;
        case NodeType::particle: p[0] = 0.40f; p[1] = 0.40f; p[2] = 0.50f; p[3] = 0.40f; break;
        case NodeType::comp:     p[0] = 0.55f; p[1] = 0.40f; p[2] = 0.50f; break;
        case NodeType::freq:     p[0] = 0.50f; p[1] = 0.40f; break;
        case NodeType::pluck:    p[0] = 0.60f; p[1] = 0.55f; p[2] = 0.80f; break;
        case NodeType::samplehold:p[0] = 0.10f; break;
        case NodeType::envf:     p[0] = 0.10f; p[1] = 0.35f; p[2] = 0.80f; break;
        case NodeType::hydra:    p[0] = 0.55f; p[1] = 0.55f; p[2] = 0.55f; p[3] = 0.60f; break;
        case NodeType::quant:    p[0] = 0.0f; p[1] = 0.0f; break;
        case NodeType::sampler:  p[0] = 0.0f; p[1] = 1.0f; p[2] = 0.5f; p[3] = 0.0f; break;
        default: break;
    }
    return p;
}

//==============================================================================
int Patch::addNode (NodeType type, float x, float y)
{
    PatchNode n;
    n.id = nextId++;
    n.type = type;
    n.x = juce::jmax (0.0f, x);
    n.y = juce::jmax (0.0f, y);
    n.params = defaultParams (type);
    nodes.push_back (n);
    rebuildOrder();
    return n.id;
}

void Patch::removeConnectionsTo (int nodeId)
{
    connections.erase (std::remove_if (connections.begin(), connections.end(),
        [nodeId] (const PatchConnection& c) { return c.to == nodeId || c.from == nodeId; }),
        connections.end());
}

void Patch::removeNode (int id)
{
    removeConnectionsTo (id);
    nodes.erase (std::remove_if (nodes.begin(), nodes.end(),
        [id] (const PatchNode& n) { return n.id == id; }), nodes.end());
    rebuildOrder();
}

const PatchNode* Patch::findNode (int id) const
{
    for (const auto& n : nodes)
        if (n.id == id) return &n;
    return nullptr;
}

PatchNode* Patch::findNode (int id)
{
    for (auto& n : nodes)
        if (n.id == id) return &n;
    return nullptr;
}

int Patch::indexOf (int id) const
{
    for (int i = 0; i < (int) nodes.size(); ++i)
        if (nodes[(size_t) i].id == id) return i;
    return -1;
}

bool Patch::wouldCycle (int fromNode, int toNode) const
{
    if (fromNode == toNode) return true;

    std::vector<int> stack { toNode };
    std::vector<int> seen;

    while (! stack.empty())
    {
        const int current = stack.back();
        stack.pop_back();
        if (current == fromNode) return true;
        if (std::find (seen.begin(), seen.end(), current) != seen.end()) continue;
        seen.push_back (current);

        for (const auto& c : connections)
            if (c.from == current)
                stack.push_back (c.to);
    }

    return false;
}

bool Patch::canConnect (int fromNode, int fromPort, int toNode, int toPort) const
{
    const auto* a = findNode (fromNode);
    const auto* b = findNode (toNode);
    if (a == nullptr || b == nullptr || fromNode == toNode)
        return false;

    const auto& sa = nodeSpec (a->type);
    const auto& sb = nodeSpec (b->type);
    if (fromPort < 0 || fromPort >= (int) sa.outputs.size()) return false;
    if (toPort < 0 || toPort >= (int) sb.inputs.size()) return false;
    if (sa.outputs[(size_t) fromPort].audio != sb.inputs[(size_t) toPort].audio) return false;

    if (wouldCycle (fromNode, toNode)) return false;

    for (const auto& c : connections)
        if (c.from == fromNode && c.fromPort == fromPort && c.to == toNode && c.toPort == toPort)
            return false;

    return true;
}

bool Patch::connect (int fromNode, int fromPort, int toNode, int toPort)
{
    if (! canConnect (fromNode, fromPort, toNode, toPort))
        return false;

    // one cable per input
    connections.erase (std::remove_if (connections.begin(), connections.end(),
        [toNode, toPort] (const PatchConnection& c) { return c.to == toNode && c.toPort == toPort; }),
        connections.end());

    connections.push_back ({ fromNode, fromPort, toNode, toPort });
    rebuildOrder();
    return true;
}

void Patch::disconnect (int fromNode, int fromPort, int toNode, int toPort)
{
    connections.erase (std::remove_if (connections.begin(), connections.end(),
        [=] (const PatchConnection& c)
        {
            return c.from == fromNode && c.fromPort == fromPort
                && c.to == toNode && c.toPort == toPort;
        }), connections.end());
    rebuildOrder();
}

bool Patch::rebuildOrder()
{
    nodeOrder.clear();

    std::unordered_map<int, int> indegree;
    std::unordered_map<int, std::vector<int>> edges;

    for (const auto& n : nodes)
        indegree[n.id] = 0;

    for (const auto& c : connections)
    {
        if (indegree.find (c.from) == indegree.end() || indegree.find (c.to) == indegree.end())
            continue;
        edges[c.from].push_back (c.to);
        indegree[c.to]++;
    }

    std::vector<int> ready;
    for (const auto& n : nodes)
        if (indegree[n.id] == 0)
            ready.push_back (n.id);

    while (! ready.empty())
    {
        const int id = ready.front();
        ready.erase (ready.begin());
        nodeOrder.push_back (id);

        for (int next : edges[id])
            if (--indegree[next] == 0)
                ready.push_back (next);
    }

    return nodeOrder.size() == nodes.size();
}

//==============================================================================
juce::ValueTree Patch::toValueTree() const
{
    juce::ValueTree tree ("PATCH");
    tree.setProperty ("nextId", nextId, nullptr);

    for (const auto& n : nodes)
    {
        juce::ValueTree nt ("NODE");
        nt.setProperty ("id", n.id, nullptr);
        nt.setProperty ("type", (int) n.type, nullptr);
        nt.setProperty ("x", n.x, nullptr);
        nt.setProperty ("y", n.y, nullptr);
        nt.setProperty ("samplePath", n.samplePath, nullptr);
        for (int i = 0; i < (int) nodeSpec (n.type).params.size(); ++i)
            nt.setProperty ("p" + juce::String (i), n.params[(size_t) i], nullptr);
        tree.appendChild (nt, nullptr);
    }

    for (const auto& c : connections)
    {
        juce::ValueTree ct ("CONNECTION");
        ct.setProperty ("from", c.from, nullptr);
        ct.setProperty ("fromPort", c.fromPort, nullptr);
        ct.setProperty ("to", c.to, nullptr);
        ct.setProperty ("toPort", c.toPort, nullptr);
        tree.appendChild (ct, nullptr);
    }

    return tree;
}

Patch Patch::fromValueTree (const juce::ValueTree& tree)
{
    Patch patch;
    if (! tree.isValid() || ! tree.hasType ("PATCH"))
        return patch;

    patch.nextId = juce::jmax (1, (int) tree.getProperty ("nextId", 1));

    for (int i = 0; i < tree.getNumChildren(); ++i)
    {
        const auto c = tree.getChild (i);
        if (c.hasType ("NODE"))
        {
            PatchNode n;
            n.id = (int) c.getProperty ("id", 0);
            n.type = nodeTypeFromIndex ((int) c.getProperty ("type", 0));
            n.x = (float) c.getProperty ("x", 0.0);
            n.y = (float) c.getProperty ("y", 0.0);
            n.samplePath = c.getProperty ("samplePath", "").toString();
            n.params = defaultParams (n.type);
            for (int p = 0; p < (int) nodeSpec (n.type).params.size(); ++p)
                n.params[(size_t) p] = (float) c.getProperty ("p" + juce::String (p), n.params[(size_t) p]);
            if (n.id > 0)
                patch.nodes.push_back (n);
        }
        else if (c.hasType ("CONNECTION"))
        {
            patch.connections.push_back ({
                (int) c.getProperty ("from", 0),
                (int) c.getProperty ("fromPort", 0),
                (int) c.getProperty ("to", 0),
                (int) c.getProperty ("toPort", 0)
            });
        }
    }

    int maxId = 0;
    for (const auto& n : patch.nodes) maxId = juce::jmax (maxId, n.id);
    patch.nextId = juce::jmax (patch.nextId, maxId + 1);
    patch.rebuildOrder();
    return patch;
}

//==============================================================================
static void wire (Patch& p, int a, int ap, int b, int bp)
{
    p.connect (a, ap, b, bp);
}

Patch makeInitPatch()
{
    Patch p;
    const int key = p.addNode (NodeType::key, 30, 60);
    const int vco = p.addNode (NodeType::vco, 270, 50);
    const int vcf = p.addNode (NodeType::vcf, 540, 40);
    const int vca = p.addNode (NodeType::vca, 810, 90);
    const int env = p.addNode (NodeType::adsr, 540, 300);
    const int lfo = p.addNode (NodeType::lfo, 270, 320);
    const int out = p.addNode (NodeType::output, 1060, 90);

    wire (p, key, 0, vco, 0);
    wire (p, key, 1, env, 0);
    wire (p, vco, 0, vcf, 0);
    wire (p, vcf, 0, vca, 0);
    wire (p, env, 0, vca, 1);
    wire (p, lfo, 0, vcf, 1);
    wire (p, vca, 0, out, 0);
    p.rebuildOrder();
    return p;
}

static Patch makeClassicLead()
{
    Patch p;
    const int key = p.addNode (NodeType::key, 20, 40);
    const int vco1 = p.addNode (NodeType::vco, 230, 30);
    const int vco2 = p.addNode (NodeType::vco, 230, 220);
    const int mix = p.addNode (NodeType::mix4, 470, 90);
    const int vcf = p.addNode (NodeType::vcf, 700, 40);
    const int vca = p.addNode (NodeType::vca, 940, 80);
    const int env = p.addNode (NodeType::adsr, 700, 280);
    const int lfo = p.addNode (NodeType::lfo, 470, 300);
    const int out = p.addNode (NodeType::output, 1140, 80);

    if (auto* n = p.findNode (vco2))
    {
        n->params[0] = 0.625f; // square
        n->params[1] = 0.54f;
        n->params[3] = 0.55f;
    }

    wire (p, key, 0, vco1, 0);
    wire (p, key, 0, vco2, 0);
    wire (p, key, 1, env, 0);
    wire (p, vco1, 0, mix, 0);
    wire (p, vco2, 0, mix, 1);
    wire (p, mix, 0, vcf, 0);
    wire (p, vcf, 0, vca, 0);
    wire (p, env, 0, vca, 1);
    wire (p, lfo, 0, vcf, 1);
    wire (p, vca, 0, out, 0);
    p.rebuildOrder();
    return p;
}

static Patch makePercussion()
{
    Patch p = makeInitPatch();
    if (auto* n = p.findNode (p.nodes[1].id))
    {
        n->params[0] = 0.375f; // saw
        n->params[3] = 1.0f;
    }
    for (auto& n : p.nodes)
    {
        if (n.type == NodeType::adsr)
        {
            n.params[0] = 0.005f;
            n.params[1] = 0.18f;
            n.params[2] = 0.0f;
            n.params[3] = 0.10f;
        }
        if (n.type == NodeType::vcf)
        {
            n.params[1] = 0.42f;
            n.params[2] = 0.55f;
        }
    }
    p.rebuildOrder();
    return p;
}

static Patch makeDrone()
{
    Patch p;
    const int key = p.addNode (NodeType::key, 30, 60);
    const int vco1 = p.addNode (NodeType::vco, 230, 40);
    const int vco2 = p.addNode (NodeType::vco, 230, 250);
    const int mix = p.addNode (NodeType::mix4, 470, 120);
    const int vcf = p.addNode (NodeType::vcf, 700, 70);
    const int vca = p.addNode (NodeType::vca, 940, 70);
    const int lfo = p.addNode (NodeType::lfo, 700, 300);
    const int out = p.addNode (NodeType::output, 1140, 70);

    if (auto* n = p.findNode (vco2))
    {
        n->params[0] = 0.375f;
        n->params[1] = 0.57f;
        n->params[3] = 0.5f;
    }
    if (auto* n = p.findNode (vca))
        n->params[1] = 0.0f; // open VCA

    wire (p, key, 0, vco1, 0);
    wire (p, key, 0, vco2, 0);
    wire (p, vco1, 0, mix, 0);
    wire (p, vco2, 0, mix, 1);
    wire (p, mix, 0, vcf, 0);
    wire (p, vcf, 0, vca, 0);
    wire (p, lfo, 0, vcf, 1);
    wire (p, vca, 0, out, 0);
    p.rebuildOrder();
    return p;
}

static Patch makeFxRack()
{
    Patch p;
    const int key = p.addNode (NodeType::key, 20, 40);
    const int vco = p.addNode (NodeType::vco, 230, 40);
    const int drive = p.addNode (NodeType::drive, 470, 40);
    const int chorus = p.addNode (NodeType::chorus, 700, 40);
    const int tape = p.addNode (NodeType::tape, 930, 40);
    const int vca = p.addNode (NodeType::vca, 930, 280);
    const int env = p.addNode (NodeType::adsr, 230, 280);
    const int delay = p.addNode (NodeType::delay, 700, 280);
    const int out = p.addNode (NodeType::output, 470, 280);

    wire (p, key, 0, vco, 0);
    wire (p, key, 1, env, 0);
    wire (p, vco, 0, drive, 0);
    wire (p, drive, 0, chorus, 0);
    wire (p, chorus, 0, tape, 0);
    wire (p, tape, 0, vca, 0);
    wire (p, env, 0, vca, 1);
    wire (p, vca, 0, delay, 0);
    wire (p, delay, 0, out, 0);
    p.rebuildOrder();
    return p;
}

int numFactoryPatches() { return 5; }

juce::String factoryPatchName (int index)
{
    static const char* names[] = { "Init Patch", "Classic Lead", "Percussion", "Drone", "FX Rack" };
    return names[juce::jlimit (0, 4, index)];
}

juce::String factoryPatchCategory (int index)
{
    static const char* cats[] = { "Init", "Lead", "Perc", "Drone", "FX" };
    return cats[juce::jlimit (0, 4, index)];
}

Patch makeFactoryPatch (int index)
{
    switch (index)
    {
        case 1: return makeClassicLead();
        case 2: return makePercussion();
        case 3: return makeDrone();
        case 4: return makeFxRack();
        default: return makeInitPatch();
    }
}

juce::File factoryPatchDirectory()
{
    auto dir = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
                   .getChildFile ("ACNA MODULAR")
                   .getChildFile ("Patches");
    if (! dir.exists())
        dir.createDirectory();
    return dir;
}

} // namespace acna::modular
