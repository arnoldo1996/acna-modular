#pragma once

#include <juce_data_structures/juce_data_structures.h>
#include <array>
#include <vector>

namespace acna::modular
{

enum class NodeType
{
    key = 0,
    vco,
    noise,
    vcf,
    vca,
    adsr,
    lfo,
    att,
    mix4,
    delay,
    reverb,
    output,
    abyss,
    fracture,
    mutant,
    subcore,
    drive,
    crush,
    tape,
    chorus,
    phaser,
    flanger,
    resonator,
    particle,
    comp,
    input,
    freq,
    pluck,
    samplehold,
    envf,
    mult,
    hydra,
    quant,
    sampler
};

constexpr int kNumNodeTypes = 34;

enum class NodeCluster { source, shape, mod, fx, util };
NodeCluster clusterOf (NodeType);
const char* clusterCode (NodeCluster);

inline std::vector<NodeType> availableNodeTypes()
{
    std::vector<NodeType> v;
    for (int i = 0; i < kNumNodeTypes; ++i)
    {
        const auto t = (NodeType) i;
#if ! defined (ACNA_MODULAR_FX)
        if (t == NodeType::input)
            continue;
#endif
        v.push_back (t);
    }
    return v;
}
constexpr int kMaxParams = 8;

struct PortSpec
{
    const char* name;
    bool audio;
};

struct NodeSpec
{
    const char* name;
    const char* code;
    std::vector<PortSpec> inputs;
    std::vector<PortSpec> outputs;
    std::vector<const char*> params;
    int width;
};

const NodeSpec& nodeSpec (NodeType);
const char* nodeTypeName (NodeType);
NodeType nodeTypeFromIndex (int);
bool isDiscreteParam (NodeType, int paramIndex);
int discreteParamCount (NodeType, int paramIndex);
juce::String discreteParamName (NodeType, int paramIndex, float normalised);

std::array<float, kMaxParams> defaultParams (NodeType);

//==============================================================================
struct PatchNode
{
    int id = 0;
    NodeType type = NodeType::vca;
    float x = 0.0f, y = 0.0f;
    std::array<float, kMaxParams> params {};
    juce::String samplePath;
};

struct PatchConnection
{
    int from = 0, fromPort = 0;
    int to = 0, toPort = 0;
};

//==============================================================================
class Patch
{
public:
    std::vector<PatchNode> nodes;
    std::vector<PatchConnection> connections;
    int nextId = 1;

    int addNode (NodeType, float x, float y);
    void removeNode (int id);
    void removeConnectionsTo (int nodeId);

    const PatchNode* findNode (int id) const;
    PatchNode* findNode (int id);
    int indexOf (int id) const;

    bool canConnect (int fromNode, int fromPort, int toNode, int toPort) const;
    bool connect (int fromNode, int fromPort, int toNode, int toPort);
    void disconnect (int fromNode, int fromPort, int toNode, int toPort);

    bool rebuildOrder();
    const std::vector<int>& order() const { return nodeOrder; }

    juce::ValueTree toValueTree() const;
    static Patch fromValueTree (const juce::ValueTree&);

private:
    std::vector<int> nodeOrder;
    bool wouldCycle (int fromNode, int toNode) const;
};

//==============================================================================
Patch makeInitPatch();
Patch makeFactoryPatch (int index);
int numFactoryPatches();
juce::String factoryPatchName (int index);
juce::String factoryPatchCategory (int index);
juce::File factoryPatchDirectory();

} // namespace acna::modular
