#include "Plugin/PluginProcessor.h"
#include "Plugin/PluginEditor.h"

ACNAModularProcessor::ACNAModularProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMETERS", acna::modular::createLayout()),
      currentPatch (std::make_shared<acna::modular::Patch> (acna::modular::makeInitPatch()))
{
    engine.setPatch (currentPatch);
}

void ACNAModularProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    engine.prepare (sampleRate, samplesPerBlock);
    engine.setPatch (currentPatch);
    keyboardState.reset();
}

void ACNAModularProcessor::releaseResources()
{
    engine.reset();
}

bool ACNAModularProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void ACNAModularProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();

    keyboardState.processNextMidiBuffer (midi, 0, buffer.getNumSamples(), true);

    if (auto* playHead = getPlayHead())
        if (auto pos = playHead->getPosition())
            if (auto bpm = pos->getBpm())
                hostBpm.store (*bpm);

    engine.process (buffer, midi, hostBpm.load());

    if (auto* m = apvts.getRawParameterValue (acna::modular::ids::master))
        buffer.applyGain (m->load());
}

void ACNAModularProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    juce::ValueTree state ("STATE");
    state.setProperty ("patchName", patchName, nullptr);
    state.appendChild (apvts.copyState(), nullptr);

    {
        std::lock_guard<std::mutex> lock (patchMutex);
        if (currentPatch != nullptr)
            state.appendChild (currentPatch->toValueTree(), nullptr);
    }

    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void ACNAModularProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        auto tree = juce::ValueTree::fromXml (*xml);
        if (! tree.isValid())
            return;

        if (auto params = tree.getChildWithName ("PARAMETERS"); params.isValid())
            apvts.replaceState (params);

        patchName = tree.getProperty ("patchName", "Init Patch").toString();

        if (auto patchTree = tree.getChildWithName ("PATCH"); patchTree.isValid())
        {
            auto p = acna::modular::Patch::fromValueTree (patchTree);
            if (! p.nodes.empty())
                setPatch (std::move (p));
        }
    }
}

acna::modular::Patch ACNAModularProcessor::getPatchCopy() const
{
    std::lock_guard<std::mutex> lock (patchMutex);
    return currentPatch != nullptr ? *currentPatch : acna::modular::makeInitPatch();
}

void ACNAModularProcessor::setPatch (acna::modular::Patch patch)
{
    patch.rebuildOrder();
    auto p = std::make_shared<acna::modular::Patch> (std::move (patch));

    {
        std::lock_guard<std::mutex> lock (patchMutex);
        currentPatch = p;
    }

    engine.setPatch (p);
    revision.fetch_add (1);
}

void ACNAModularProcessor::loadFactoryPatch (int index)
{
    patchName = acna::modular::factoryPatchName (index);
    setPatch (acna::modular::makeFactoryPatch (index));
}

juce::String ACNAModularProcessor::getPatchName() const
{
    return patchName;
}

void ACNAModularProcessor::setPatchName (const juce::String& name)
{
    patchName = name;
}

bool ACNAModularProcessor::savePatchToFile (const juce::File& file)
{
    acna::modular::Patch p = getPatchCopy();
    if (auto xml = p.toValueTree().createXml())
        return xml->writeTo (file);
    return false;
}

bool ACNAModularProcessor::loadPatchFromFile (const juce::File& file)
{
    if (! file.existsAsFile())
        return false;

    if (auto xml = juce::XmlDocument::parse (file))
    {
        auto tree = juce::ValueTree::fromXml (*xml);
        auto p = acna::modular::Patch::fromValueTree (tree);
        if (p.nodes.empty())
            return false;

        patchName = file.getFileNameWithoutExtension();
        setPatch (std::move (p));
        return true;
    }

    return false;
}

juce::AudioProcessorEditor* ACNAModularProcessor::createEditor()
{
    return new ACNAModularEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ACNAModularProcessor();
}
