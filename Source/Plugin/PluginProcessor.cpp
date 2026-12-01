#include "Plugin/PluginProcessor.h"
#include "Plugin/PluginEditor.h"

ACNAModularProcessor::ACNAModularProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMETERS", acna::modular::createLayout()),
      presets (apvts)
{
}

void ACNAModularProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    engine.prepare (sampleRate, samplesPerBlock);
    engine.setParams (acna::modular::readEngineParams (apvts));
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

    engine.setParams (acna::modular::readEngineParams (apvts));
    engine.process (buffer, midi, hostBpm.load());
}

void ACNAModularProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("presetName", presets.currentName(), nullptr);

    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void ACNAModularProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        auto tree = juce::ValueTree::fromXml (*xml);
        if (tree.isValid())
        {
            apvts.replaceState (tree);
            engine.setParams (acna::modular::readEngineParams (apvts));
        }
    }
}

juce::AudioProcessorEditor* ACNAModularProcessor::createEditor()
{
    return new ACNAModularEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ACNAModularProcessor();
}
