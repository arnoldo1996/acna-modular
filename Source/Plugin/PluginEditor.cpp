#include "Plugin/PluginEditor.h"
#include "Plugin/PluginProcessor.h"
#include "Core/Params.h"
#include "AcnaBrand.h"
#include <algorithm>

using namespace acna::modular;

ACNAModularEditor::ACNAModularEditor (ACNAModularProcessor& p)
    : AudioProcessorEditor (&p),
      proc (p),
      keyboard (p.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard)
{
    juce::LookAndFeel::setDefaultLookAndFeel (&lnf);

    addAndMakeVisible (palette);
    addAndMakeVisible (canvas);
    addAndMakeVisible (presetBox);
    for (auto* b : { &prev, &next, &initBtn, &saveBtn, &loadBtn })
        addAndMakeVisible (*b);
    addAndMakeVisible (master);
    addAndMakeVisible (meter);

    master.setSliderStyle (juce::Slider::LinearHorizontal);
    master.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    masterAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        proc.apvts, ids::master, master);

    presetBox.setColour (juce::ComboBox::backgroundColourId, theme::paper);
    presetBox.onChange = [this] { loadPresetId (presetBox.getSelectedId()); };

    prev.onClick = [this]
    {
        const int n = presetBox.getNumItems();
        if (n > 0)
        {
            int id = presetBox.getSelectedId();
            id = id <= 1 ? n : id - 1;
            presetBox.setSelectedId (id, juce::sendNotificationSync);
        }
    };
    next.onClick = [this]
    {
        const int n = presetBox.getNumItems();
        if (n > 0)
        {
            int id = presetBox.getSelectedId();
            id = id >= n ? 1 : id + 1;
            presetBox.setSelectedId (id, juce::sendNotificationSync);
        }
    };
    initBtn.onClick = [this] { loadPresetId (1); };
    saveBtn.onClick = [this] { savePatch(); };
    loadBtn.onClick = [this] { loadPatch(); };

    palette.onAdd = [this] (NodeType type) { canvas.addNode (type); };

    canvas.setPatch (proc.getPatchCopy());
    localRevision = proc.getPatchRevision();
    canvas.onPatchChanged = [this] (const Patch& p)
    {
        proc.setPatch (p);
        localRevision = proc.getPatchRevision();
        statusText = "PATCH UPDATED  Â·  " + juce::String (p.nodes.size()) + " NODES  Â·  "
                     + juce::String (p.connections.size()) + " CABLES";
        repaint();
    };
    canvas.onStatus = [this] (const juce::String& s) { statusText = s; repaint(); };

    keyboard.setAvailableRange (24, 96);
    keyboard.setOctaveForMiddleC (4);
    keyboard.setScrollButtonsVisible (false);
    keyboard.setColour (juce::MidiKeyboardComponent::whiteNoteColourId, juce::Colour (0xfffffdf8));
    keyboard.setColour (juce::MidiKeyboardComponent::blackNoteColourId, theme::ink);
    keyboard.setColour (juce::MidiKeyboardComponent::keySeparatorLineColourId, theme::line);
    keyboard.setColour (juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, theme::selected.withAlpha (0.22f));
    keyboard.setColour (juce::MidiKeyboardComponent::keyDownOverlayColourId, theme::selected.withAlpha (0.55f));
    addAndMakeVisible (keyboard);

    refreshPresetBox();

    if (auto preset = juce::SystemStats::getEnvironmentVariable ("ACNA_MODULAR_PRESET", {});
        preset.isNotEmpty())
    {
        loadPresetId (preset.getIntValue() + 1);
    }

    setResizable (true, true);
    setResizeLimits (1200, 760, 2400, 1600);
    setSize (1560, 940);
    setWantsKeyboardFocus (true);
    startTimerHz (30);
}

ACNAModularEditor::~ACNAModularEditor()
{
    juce::LookAndFeel::setDefaultLookAndFeel (nullptr);
}

//==============================================================================
void ACNAModularEditor::refreshPresetBox()
{
    presetBox.clear (juce::dontSendNotification);
    userFiles.clear();

    const int factoryCount = proc.getNumFactoryPatches();
    for (int i = 0; i < factoryCount; ++i)
        presetBox.addItem (proc.getFactoryName (i), i + 1);

    auto files = proc.patchDirectory().findChildFiles (juce::File::findFiles, false, "*.acnamod");
    for (const auto& f : files)
        userFiles.push_back (f);

    std::sort (userFiles.begin(), userFiles.end(),
               [] (const juce::File& a, const juce::File& b)
               { return a.getFileName().compareIgnoreCase (b.getFileName()) < 0; });

    for (int i = 0; i < (int) userFiles.size(); ++i)
        presetBox.addItem (userFiles[(size_t) i].getFileNameWithoutExtension(), factoryCount + i + 1);

    const auto current = proc.getPatchName();
    int selected = 1;
    for (int i = 0; i < factoryCount; ++i)
        if (proc.getFactoryName (i) == current)
            selected = i + 1;
    for (int i = 0; i < (int) userFiles.size(); ++i)
        if (userFiles[(size_t) i].getFileNameWithoutExtension() == current)
            selected = factoryCount + i + 1;

    presetBox.setSelectedId (selected, juce::dontSendNotification);
}

void ACNAModularEditor::loadPresetId (int id)
{
    if (id <= 0)
        return;

    const int factoryCount = proc.getNumFactoryPatches();

    if (id <= factoryCount)
    {
        proc.loadFactoryPatch (id - 1);
        statusText = "LOADED  " + proc.getPatchName().toUpperCase();
    }
    else
    {
        const int index = id - factoryCount - 1;
        if (index >= 0 && index < (int) userFiles.size())
        {
            if (proc.loadPatchFromFile (userFiles[(size_t) index]))
                statusText = "LOADED  " + proc.getPatchName();
            else
                statusText = "COULD NOT LOAD PATCH";
        }
    }

    canvas.setPatch (proc.getPatchCopy());
    localRevision = proc.getPatchRevision();
    refreshPresetBox();
    repaint();
}

void ACNAModularEditor::savePatch()
{
    auto chooser = std::make_shared<juce::FileChooser> (
        "Save patch", proc.patchDirectory().getChildFile (proc.getPatchName() + ".acnamod"),
        "*.acnamod");

    chooser->launchAsync (juce::FileBrowserComponent::saveMode
                            | juce::FileBrowserComponent::canSelectFiles
                            | juce::FileBrowserComponent::warnAboutOverwriting,
        [this, chooser] (const juce::FileChooser& fc)
        {
            auto file = fc.getResult();
            if (file.getFullPathName().isEmpty())
                return;

            file = file.withFileExtension (".acnamod");
            if (proc.savePatchToFile (file))
            {
                proc.setPatchName (file.getFileNameWithoutExtension());
                refreshPresetBox();
                statusText = "SAVED  " + file.getFileName();
                repaint();
            }
            else
            {
                statusText = "SAVE FAILED";
                repaint();
            }
        });
}

void ACNAModularEditor::loadPatch()
{
    auto chooser = std::make_shared<juce::FileChooser> (
        "Load patch", proc.patchDirectory(), "*.acnamod");

    chooser->launchAsync (juce::FileBrowserComponent::openMode
                            | juce::FileBrowserComponent::canSelectFiles,
        [this, chooser] (const juce::FileChooser& fc)
        {
            auto file = fc.getResult();
            if (! file.existsAsFile())
                return;

            if (proc.loadPatchFromFile (file))
            {
                canvas.setPatch (proc.getPatchCopy());
                localRevision = proc.getPatchRevision();
                refreshPresetBox();
                statusText = "LOADED  " + file.getFileName();
            }
            else
            {
                statusText = "LOAD FAILED";
            }
            repaint();
        });
}

//==============================================================================
bool ACNAModularEditor::keyPressed (const juce::KeyPress& key)
{
    if (acna::brandtheme::handleThemeKey (key))
    {
        repaint();
        return true;
    }
    return false;
}

void ACNAModularEditor::paint (juce::Graphics& g)
{
    g.fillAll (theme::bg);

    g.setColour (theme::paper);
    g.fillRect (0, 0, getWidth(), 56);
    g.setColour (theme::ink);
    g.fillRect (0, 54, getWidth(), 2);

    acna::brand::drawMark (g, juce::Rectangle<float> (12.0f, 6.0f, 12.0f, 12.0f),
                           theme::ink, acna::brand::copper);
    g.setFont (theme::titleFont (18.0f));
    g.drawText ("MODULAR / PATCH", 12, 18, 210, 22, juce::Justification::centredLeft, false);
    g.setColour (theme::muted);
    g.setFont (theme::font (6.8f));
#if defined (ACNA_MODULAR_FX)
    g.drawText ("NODE PATCHER  Â·  FX  Â·  0.4", 13, 39, 190, 10, juce::Justification::centredLeft, false);
#else
    g.drawText ("NODE PATCHER  Â·  INSTRUMENT  Â·  0.4", 13, 39, 240, 10, juce::Justification::centredLeft, false);
#endif

    g.setColour (theme::muted);
    g.setFont (theme::font (7.0f));
    g.drawText ("PATCH", 220, 4, 60, 10, juce::Justification::centredLeft, false);
    g.drawText ("MASTER", getWidth() - 222, 4, 80, 10, juce::Justification::centredLeft, false);
    g.drawText ("OUT", getWidth() - 82, 4, 60, 10, juce::Justification::centredLeft, false);

    g.setColour (theme::line);
    g.fillRect (statusArea.getX(), statusArea.getY(), statusArea.getWidth(), 1);
    g.setColour (theme::muted);
    g.setFont (theme::font (7.0f));
    auto text = statusText.isNotEmpty()
        ? statusText
        : "READY  Â·  DRAG OUTPUT â†’ INPUT TO PATCH  Â·  RIGHT-CLICK TO ADD  Â·  DEL REMOVES";
    g.drawText (text, statusArea.reduced (12, 0), juce::Justification::centredLeft, true);

    g.setColour (theme::paper);
    g.fillRect (0, getHeight() - 94, getWidth(), 94);
    g.setColour (theme::ink);
    g.fillRect (0, getHeight() - 94, getWidth(), 1);
    g.setColour (theme::muted);
    g.setFont (theme::font (6.8f));
    g.drawText ("KEYBOARD  C1 â†’ C7  Â·  MIDI IN", 14, getHeight() - 92, 300, 10,
                juce::Justification::centredLeft, false);
}

void ACNAModularEditor::resized()
{
    auto area = getLocalBounds();
    area.removeFromTop (56);

    auto keyboardArea = area.removeFromBottom (94);
    keyboard.setBounds (keyboardArea.reduced (12, 6).withTrimmedTop (16));

    int whiteKeys = 0;
    for (int n = 24; n <= 96; ++n)
        if (! juce::MidiMessage::isMidiNoteBlack (n))
            ++whiteKeys;
    keyboard.setKeyWidth ((float) keyboard.getWidth() / (float) juce::jmax (1, whiteKeys));

    statusArea = area.removeFromBottom (22);

    palette.setBounds (area.removeFromLeft (220));
    canvas.setBounds (area);

    const int W = getWidth();
    prev.setBounds (220, 19, 24, 24);
    presetBox.setBounds (250, 17, 250, 26);
    next.setBounds (504, 19, 24, 24);
    initBtn.setBounds (538, 19, 46, 24);
    saveBtn.setBounds (590, 19, 50, 24);
    loadBtn.setBounds (646, 19, 50, 24);

    master.setBounds (W - 222, 24, 130, 18);
    meter.setBounds (W - 82, 20, 56, 18);
}

void ACNAModularEditor::timerCallback()
{
    ++tick;
    meterL = juce::jmax (proc.engine.peakLeft(), meterL * 0.80f);
    meterR = juce::jmax (proc.engine.peakRight(), meterR * 0.80f);
    meter.setLevels (meterL, meterR);

    if (const int rev = proc.getPatchRevision(); rev != localRevision)
    {
        localRevision = rev;
        canvas.setPatch (proc.getPatchCopy());
        refreshPresetBox();
        repaint();
    }

    if (snapshotTick < 0)
    {
        if (auto path = juce::SystemStats::getEnvironmentVariable ("ACNA_MODULAR_SNAPSHOT", {});
            path.isNotEmpty())
        {
            snapshotTick = tick + 24;
            snapshotPath = path;
        }
        else
        {
            snapshotTick = 0;
        }
    }
    else if (snapshotTick > 0 && tick >= snapshotTick)
    {
        snapshotTick = 0;
        auto img = createComponentSnapshot (getLocalBounds(), true, 2.0f);
        juce::File out (snapshotPath);
        out.deleteFile();
        if (auto stream = out.createOutputStream())
        {
            juce::PNGImageFormat png;
            png.writeImageToStream (img, *stream);
        }
    }
}

