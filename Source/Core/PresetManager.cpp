#include "Core/PresetManager.h"
#include "Core/Params.h"

namespace acna::modular
{

namespace
{
struct FactoryPreset
{
    const char* name;
    const char* category;
    std::vector<std::pair<const char*, float>> values;
};

static const FactoryPreset factoryPresets[] =
{
    { "Init Patch", "Init", {} },
    { "Glass Garden", "Light", {
        { ids::sourceType, 0 }, { ids::sourceShape, 0.18f }, { ids::sourceAux, 0.12f },
        { ids::filterType, 1 }, { ids::filterCutoff, 3200.0f }, { ids::filterRes, 0.28f },
        { ids::shaperType, 0 }, { ids::motionType, 0 }, { ids::motionMix, 0.42f }, { ids::motionRate, 0.32f },
        { ids::spaceType, 1 }, { ids::spaceMix, 0.52f }, { ids::spaceTime, 0.58f },
        { ids::ampAttack, 0.012f }, { ids::ampDecay, 0.9f }, { ids::ampSustain, 0.62f }, { ids::ampRelease, 1.4f }
    } },
    { "Iron Root", "Bass", {
        { ids::sourceType, 2 }, { ids::sourceShape, 0.58f }, { ids::sourceAux, 0.30f },
        { ids::filterType, 1 }, { ids::filterCutoff, 680.0f }, { ids::filterRes, 0.42f }, { ids::filterDrive, 0.48f },
        { ids::shaperType, 3 }, { ids::shaperAmount, 0.42f }, { ids::shaperTone, 0.45f },
        { ids::motionType, 0 }, { ids::motionMix, 0.28f }, { ids::spaceType, 0 }, { ids::spaceMix, 0.30f },
        { ids::ampAttack, 0.004f }, { ids::ampDecay, 0.4f }, { ids::ampSustain, 0.82f }, { ids::ampRelease, 0.28f }
    } },
    { "Noise Bloom", "Texture", {
        { ids::sourceType, 3 }, { ids::sourceTune, -7.0f }, { ids::sourceShape, 0.55f }, { ids::sourceAux, 0.55f },
        { ids::filterType, 4 }, { ids::filterCutoff, 1800.0f }, { ids::filterRes, 0.62f },
        { ids::motionType, 3 }, { ids::motionMix, 0.46f }, { ids::motionRate, 3.2f }, { ids::motionDepth, 0.7f },
        { ids::spaceType, 1 }, { ids::spaceMix, 0.58f }, { ids::spaceTime, 0.72f },
        { ids::ampAttack, 0.6f }, { ids::ampDecay, 2.0f }, { ids::ampSustain, 0.55f }, { ids::ampRelease, 2.8f }
    } },
    { "FM Bell", "Bright", {
        { ids::sourceType, 1 }, { ids::sourceShape, 0.52f }, { ids::sourceAux, 0.38f }, { ids::sourceMix, 0.24f },
        { ids::filterType, 2 }, { ids::filterCutoff, 5200.0f }, { ids::filterRes, 0.18f },
        { ids::motionType, 0 }, { ids::motionMix, 0.30f }, { ids::spaceType, 2 }, { ids::spaceMix, 0.48f },
        { ids::ampAttack, 0.001f }, { ids::ampDecay, 1.8f }, { ids::ampSustain, 0.0f }, { ids::ampRelease, 1.6f }
    } },
    { "Tape Dusk", "Tape", {
        { ids::sourceType, 2 }, { ids::sourceShape, 0.34f }, { ids::sourceAux, 0.22f },
        { ids::filterType, 0 }, { ids::filterCutoff, 920.0f }, { ids::filterRes, 0.25f }, { ids::filterDrive, 0.35f },
        { ids::shaperType, 3 }, { ids::shaperAmount, 0.55f }, { ids::shaperTone, 0.38f },
        { ids::motionType, 1 }, { ids::motionMix, 0.34f }, { ids::spaceType, 0 }, { ids::spaceMix, 0.42f },
        { ids::ampAttack, 0.02f }, { ids::ampDecay, 0.8f }, { ids::ampSustain, 0.7f }, { ids::ampRelease, 1.0f }
    } },
    { "Prism Lead", "Lead", {
        { ids::sourceType, 0 }, { ids::sourceShape, 0.72f }, { ids::sourceAux, 0.18f },
        { ids::filterType, 1 }, { ids::filterCutoff, 2600.0f }, { ids::filterRes, 0.34f }, { ids::filterDrive, 0.18f },
        { ids::shaperType, 1 }, { ids::shaperAmount, 0.14f }, { ids::shaperTone, 0.72f },
        { ids::motionType, 1 }, { ids::motionMix, 0.36f }, { ids::spaceType, 3 }, { ids::spaceMix, 0.30f },
        { ids::glide, 0.08f }, { ids::ampAttack, 0.004f }, { ids::ampDecay, 0.25f }, { ids::ampSustain, 0.78f }, { ids::ampRelease, 0.35f }
    } },
    { "Submerge", "Ambient", {
        { ids::sourceType, 3 }, { ids::sourceTune, -14.0f }, { ids::sourceShape, 0.30f }, { ids::sourceAux, 0.30f },
        { ids::filterType, 1 }, { ids::filterCutoff, 420.0f }, { ids::filterRes, 0.48f },
        { ids::motionType, 2 }, { ids::motionMix, 0.40f }, { ids::motionRate, 0.18f }, { ids::motionDepth, 0.55f },
        { ids::spaceType, 1 }, { ids::spaceMix, 0.62f }, { ids::spaceTime, 0.84f }, { ids::spaceFeedback, 0.48f },
        { ids::ampAttack, 0.8f }, { ids::ampDecay, 2.5f }, { ids::ampSustain, 0.62f }, { ids::ampRelease, 3.5f }
    } },
};

static constexpr int kNumFactory = (int) (sizeof (factoryPresets) / sizeof (factoryPresets[0]));
} // namespace

//==============================================================================
PresetManager::PresetManager (juce::AudioProcessorValueTreeState& state) : apvts (state)
{
    refresh();
}

juce::File PresetManager::presetDirectory() const
{
    auto dir = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
                   .getChildFile ("ACNA MODULAR")
                   .getChildFile ("Presets");
    if (! dir.exists())
        dir.createDirectory();
    return dir;
}

void PresetManager::refresh()
{
    const auto previous = currentName();
    items.clear();

    for (int i = 0; i < kNumFactory; ++i)
        items.push_back ({ factoryPresets[i].name, factoryPresets[i].category, true, {} });

    const auto files = presetDirectory().findChildFiles (juce::File::findFiles, false, "*.acnamod");
    for (const auto& f : files)
        items.push_back ({ f.getFileNameWithoutExtension(), "User", false, f });

    current = -1;
    for (int i = 0; i < (int) items.size(); ++i)
        if (items[(size_t) i].name == previous)
            current = i;

    if (current < 0 && ! items.empty())
        current = 0;

    notify();
}

juce::String PresetManager::currentName() const
{
    if (current >= 0 && current < (int) items.size())
        return items[(size_t) current].name;
    return currentPresetName;
}

void PresetManager::notify()
{
    if (onChange)
        onChange();
}

void PresetManager::resetToDefaults()
{
    for (auto* p : apvts.processor.getParameters())
        if (p != nullptr)
            p->setValueNotifyingHost (p->getDefaultValue());
}

void PresetManager::applyFactory (int index)
{
    if (index < 0 || index >= kNumFactory)
        return;

    resetToDefaults();

    for (const auto& [id, value] : factoryPresets[index].values)
    {
        if (auto* p = apvts.getParameter (id))
            p->setValueNotifyingHost (p->convertTo0to1 (value));
    }

    currentPresetName = factoryPresets[index].name;
}

bool PresetManager::loadIndex (int index)
{
    if (index < 0 || index >= (int) items.size())
        return false;

    const auto entry = items[(size_t) index];

    if (entry.factory)
    {
        applyFactory (index);
        current = index;
        notify();
        return true;
    }

    return loadFile (entry.file);
}

void PresetManager::step (int delta)
{
    if (items.empty())
        return;

    const int next = (current + delta + (int) items.size()) % (int) items.size();
    loadIndex (next);
}

bool PresetManager::saveCurrent (const juce::String& name, const juce::String& category)
{
    juce::ignoreUnused (category);

    auto safe = name.trim();
    if (safe.isEmpty())
        return false;

    safe = safe.replaceCharacters ("\\/:*?\"<>|", "_________");

    auto file = presetDirectory().getChildFile (safe + ".acnamod");
    if (auto xml = apvts.copyState().createXml())
    {
        if (xml->writeTo (file))
        {
            currentPresetName = safe;
            refresh();
            for (int i = 0; i < (int) items.size(); ++i)
                if (! items[(size_t) i].factory && items[(size_t) i].name == safe)
                    current = i;
            notify();
            return true;
        }
    }

    return false;
}

bool PresetManager::loadFile (const juce::File& file)
{
    if (! file.existsAsFile())
        return false;

    if (auto xml = juce::XmlDocument::parse (file))
    {
        auto tree = juce::ValueTree::fromXml (*xml);
        if (! tree.isValid())
            return false;

        apvts.replaceState (tree);
        currentPresetName = file.getFileNameWithoutExtension();

        for (int i = 0; i < (int) items.size(); ++i)
            if (! items[(size_t) i].factory && items[(size_t) i].file == file)
                current = i;

        notify();
        return true;
    }

    return false;
}

bool PresetManager::deleteIndex (int index)
{
    if (index < 0 || index >= (int) items.size())
        return false;

    const auto entry = items[(size_t) index];
    if (entry.factory)
        return false;

    if (entry.file.deleteFile())
    {
        refresh();
        return true;
    }

    return false;
}

} // namespace acna::modular
