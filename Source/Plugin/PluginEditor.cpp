#include "Plugin/PluginEditor.h"
#include "Plugin/PluginProcessor.h"

using namespace acna::modular;

//==============================================================================
ACNAModularEditor::ACNAModularEditor (ACNAModularProcessor& p)
    : AudioProcessorEditor (&p),
      proc (p),
      patchBay (p.apvts),
      modPanel (p.apvts),
      keyboard (p.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard),
      master (p.apvts, ids::master, "MASTER", theme::sand, 40.0f)
{
    juce::LookAndFeel::setDefaultLookAndFeel (&lnf);

    std::array<ModuleCard::KnobSpec, 4> srcSpecs = {{
        { ids::sourceTune,  { "TUNE", "TUNE", "TUNE", "TUNE" } },
        { ids::sourceShape, { "MORPH", "FM DEPTH", "DETUNE", "COLOR" } },
        { ids::sourceAux,   { "SUB", "RATIO", "SUB", "RES" } },
        { ids::sourceMix,   { "NOISE", "FEEDBACK", "MIX", "LEVEL" } }
    }};

    std::array<ModuleCard::KnobSpec, 4> fltSpecs = {{
        { ids::filterCutoff, std::vector<juce::String> (5, "CUTOFF") },
        { ids::filterRes,    std::vector<juce::String> (5, "RES") },
        { ids::filterDrive,  std::vector<juce::String> (5, "DRIVE") },
        { ids::filterMix,    std::vector<juce::String> (5, "MIX") }
    }};

    std::array<ModuleCard::KnobSpec, 4> shpSpecs = {{
        { ids::shaperAmount, { "AMOUNT", "AMOUNT", "AMOUNT", "AMOUNT" } },
        { ids::shaperTone,   { "TONE", "TONE", "TONE", "TONE" } },
        { ids::shaperBias,   { "BIAS", "BIAS", "BIAS", "BIAS" } },
        { ids::shaperMix,    { "MIX", "MIX", "MIX", "MIX" } }
    }};

    std::array<ModuleCard::KnobSpec, 4> motSpecs = {{
        { ids::motionRate,     { "RATE", "RATE", "RATE", "RATE" } },
        { ids::motionDepth,    { "DEPTH", "DEPTH", "DEPTH", "DEPTH" } },
        { ids::motionFeedback, { "FEEDBACK", "FEEDBACK", "FEEDBACK", "FEEDBACK" } },
        { ids::motionMix,      { "MIX", "MIX", "MIX", "MIX" } }
    }};

    std::array<ModuleCard::KnobSpec, 4> spcSpecs = {{
        { ids::spaceTime,     { "TIME", "SIZE", "TUNE", "WIDTH" } },
        { ids::spaceFeedback, { "FEEDBACK", "DECAY", "DECAY", "FEEDBACK" } },
        { ids::spaceTone,     { "TONE", "DAMP", "TONE", "TONE" } },
        { ids::spaceMix,      { "MIX", "MIX", "MIX", "MIX" } }
    }};

    modules[0] = std::make_unique<ModuleCard> (p.apvts, "SOURCE", ids::sourceType,
                                               juce::StringArray (kSourceNames, kNumSources),
                                               theme::ice, srcSpecs);
    modules[1] = std::make_unique<ModuleCard> (p.apvts, "FILTER", ids::filterType,
                                               juce::StringArray (kFilterNames, kNumFilters),
                                               theme::coral, fltSpecs);
    modules[2] = std::make_unique<ModuleCard> (p.apvts, "SHAPER", ids::shaperType,
                                               juce::StringArray (kShaperNames, kNumShapers),
                                               theme::lime, shpSpecs);
    modules[3] = std::make_unique<ModuleCard> (p.apvts, "MOTION", ids::motionType,
                                               juce::StringArray (kMotionNames, kNumMotions),
                                               theme::violet, motSpecs);
    modules[4] = std::make_unique<ModuleCard> (p.apvts, "SPACE", ids::spaceType,
                                               juce::StringArray (kSpaceNames, kNumSpaces),
                                               theme::sand, spcSpecs);

    for (auto& m : modules)
        addAndMakeVisible (*m);

    addAndMakeVisible (patchBay);
    addAndMakeVisible (modPanel);

    addAndMakeVisible (presetBox);
    presetBox.setColour (juce::ComboBox::backgroundColourId, theme::inset);

    for (auto* b : { &prev, &next, &initBtn, &saveBtn, &loadBtn })
    {
        b->setColour (juce::TextButton::buttonColourId, theme::panelAlt);
        addAndMakeVisible (*b);
    }

    addAndMakeVisible (master);
    addAndMakeVisible (meter);

    keyboard.setAvailableRange (24, 96);
    keyboard.setKeyWidth (17.0f);
    keyboard.setOctaveForMiddleC (4);
    keyboard.setScrollButtonsVisible (false);
    keyboard.setColour (juce::MidiKeyboardComponent::whiteNoteColourId, juce::Colour (0xffdbe6f2));
    keyboard.setColour (juce::MidiKeyboardComponent::blackNoteColourId, juce::Colour (0xff0b1220));
    keyboard.setColour (juce::MidiKeyboardComponent::keySeparatorLineColourId, juce::Colour (0xff2a3446));
    keyboard.setColour (juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, theme::ice.withAlpha (0.18f));
    keyboard.setColour (juce::MidiKeyboardComponent::keyDownOverlayColourId, theme::ice.withAlpha (0.55f));
    addAndMakeVisible (keyboard);

    presetBox.onChange = [this]
    {
        const int id = presetBox.getSelectedId();
        if (id > 0)
            proc.presets.loadIndex (id - 1);
    };

    prev.onClick = [this] { proc.presets.step (-1); };
    next.onClick = [this] { proc.presets.step (1); };
    initBtn.onClick = [this] { proc.presets.loadIndex (0); };
    saveBtn.onClick = [this] { showSaveDialog(); };
    loadBtn.onClick = [this]
    {
        auto chooser = std::make_shared<juce::FileChooser> (
            "Load patch", proc.presets.presetDirectory(), "*.acnamod");
        chooser->launchAsync (juce::FileBrowserComponent::openMode
                                | juce::FileBrowserComponent::canSelectFiles,
                              [this, chooser] (const juce::FileChooser& fc)
                              {
                                  const auto file = fc.getResult();
                                  if (file.existsAsFile())
                                      proc.presets.loadFile (file);
                              });
    };

    proc.presets.onChange = [this]
    {
        refreshPresetBox();
        repaint();
    };

    refreshPresetBox();

    setResizable (true, true);
    setResizeLimits (1200, 760, 2400, 1500);
    setSize (1440, 900);
    setWantsKeyboardFocus (true);

    if (auto preset = juce::SystemStats::getEnvironmentVariable ("ACNA_MODULAR_PRESET", {});
        preset.isNotEmpty())
    {
        proc.presets.loadIndex (preset.getIntValue());
    }

    startTimerHz (30);
}

ACNAModularEditor::~ACNAModularEditor()
{
    proc.presets.onChange = nullptr;
    juce::LookAndFeel::setDefaultLookAndFeel (nullptr);
}

//==============================================================================
void ACNAModularEditor::refreshPresetBox()
{
    presetBox.clear (juce::dontSendNotification);
    const auto& entries = proc.presets.entries();

    for (int i = 0; i < (int) entries.size(); ++i)
        presetBox.addItem (entries[(size_t) i].name, i + 1);

    presetBox.setSelectedId (proc.presets.currentIndex() + 1, juce::dontSendNotification);
}

void ACNAModularEditor::showSaveDialog()
{
    auto* aw = new juce::AlertWindow ("Save patch", "Name this patch",
                                      juce::MessageBoxIconType::NoIcon, this);
    aw->addTextEditor ("name", proc.presets.currentName(), "Patch name");
    aw->addButton ("Save", 1);
    aw->addButton ("Cancel", 0);

    aw->enterModalState (true,
        juce::ModalCallbackFunction::create ([this, aw] (int result)
        {
            if (result == 1)
                proc.presets.saveCurrent (aw->getTextEditorContents ("name"));
        }), true);
}

//==============================================================================
void ACNAModularEditor::paint (juce::Graphics& g)
{
    g.fillAll (theme::bg);

    auto b = getLocalBounds().toFloat();
    juce::ColourGradient wash (theme::panelAlt.withAlpha (0.65f), b.getCentreX(), b.getY(),
                               theme::bg.withAlpha (0.0f), b.getCentreX(), b.getY() + 280.0f, false);
    g.setGradientFill (wash);
    g.fillRect (b);

    g.setColour (theme::line);
    g.fillRect (0.0f, 63.0f, b.getWidth(), 1.0f);

    // brand
    g.setColour (theme::ice);
    g.fillRect (16, 14, 4, 36);
    g.setColour (theme::ice);
    g.setFont (theme::titleFont (8.5f));
    g.drawText ("ACNA", 28, 11, 150, 11, juce::Justification::centredLeft, false);
    g.setColour (theme::text);
    g.setFont (theme::titleFont (22.0f));
    g.drawText ("MODULAR", 28, 20, 210, 26, juce::Justification::centredLeft, false);
    g.setColour (theme::textOff);
    g.setFont (theme::titleFont (7.5f));
    g.drawText ("SEMI-MODULAR POLYSYNTH", 29, 46, 210, 10, juce::Justification::centredLeft, false);

    g.setColour (theme::textOff);
    g.setFont (theme::titleFont (7.5f));
    g.drawText ("PATCH", 246, 6, 80, 10, juce::Justification::centredLeft, false);

    const int W = getWidth();
    g.setColour (theme::textOff);
    g.setFont (theme::titleFont (7.5f));
    g.drawText ("TEMPO", W - 360, 10, 60, 10, juce::Justification::centredLeft, false);
    g.setColour (theme::text);
    g.setFont (theme::mono (15.0f));
    g.drawText (juce::String (proc.hostBpm.load(), 1), W - 360, 22, 66, 18,
                juce::Justification::centredLeft, false);
    g.setColour (theme::textOff);
    g.setFont (theme::font (7.5f));
    g.drawText ("BPM", W - 298, 27, 28, 10, juce::Justification::centredLeft, false);

    g.setColour (theme::textOff);
    g.setFont (theme::titleFont (7.5f));
    g.drawText ("OUTPUT", W - 172, 9, 80, 10, juce::Justification::centredLeft, false);

    // signal-flow card
    if (! signalArea.isEmpty())
    {
        theme::drawCard (g, signalArea.toFloat(), theme::ice, "SIGNAL FLOW", "SERIAL AUDIO PATH");

        auto r = signalArea.reduced (14, 6);
        r.removeFromTop (34);

        static const char* names[6] = { "SOURCE", "FILTER", "SHAPER", "MOTION", "SPACE", "OUT" };
        const juce::Colour cols[6] = { theme::ice, theme::coral, theme::lime,
                                       theme::violet, theme::sand, theme::textDim };

        const int gap = 8;
        const int bw = (r.getWidth() - gap * 5) / 6;

        for (int i = 0; i < 6; ++i)
        {
            auto box = juce::Rectangle<float> ((float) (r.getX() + i * (bw + gap)),
                                               (float) r.getY(), (float) bw, 40.0f);
            g.setColour (theme::inset);
            g.fillRoundedRectangle (box, 5.0f);
            g.setColour (cols[i].withAlpha (0.8f));
            g.drawRoundedRectangle (box, 5.0f, 1.0f);

            g.setColour (cols[i]);
            g.setFont (theme::titleFont (8.0f));
            g.drawText (names[i], box.toNearestInt(), juce::Justification::centred, false);

            if (i < 5)
            {
                juce::Path arrow;
                const float ax = box.getRight() + 2.0f;
                const float ay = box.getCentreY();
                arrow.addTriangle (ax, ay - 3.0f, ax, ay + 3.0f, ax + 4.0f, ay);
                g.setColour (theme::lineStrong);
                g.fillPath (arrow);
            }
        }

        g.setColour (theme::textOff);
        g.setFont (theme::mono (7.5f));
        g.drawText ("8 VOICES  ·  12 ROUTES  ·  0 SAMPLES LATENCY",
                    r.getX(), r.getY() + 48, r.getWidth(), 14,
                    juce::Justification::centredLeft, false);
    }

    // keyboard card
    auto kb = getLocalBounds().reduced (12, 0).removeFromBottom (108);
    g.setColour (theme::panel);
    g.fillRoundedRectangle (kb.toFloat(), 10.0f);
    g.setColour (theme::line);
    g.drawRoundedRectangle (kb.toFloat().reduced (0.5f), 10.0f, 1.0f);
    g.setColour (theme::textOff);
    g.setFont (theme::titleFont (8.0f));
    g.drawText ("KEYBOARD  ·  C1 → C7  ·  MIDI IN", kb.getX() + 14, kb.getY() + 4, 300, 12,
                juce::Justification::centredLeft, false);
}

void ACNAModularEditor::resized()
{
    auto area = getLocalBounds();
    area.removeFromTop (64);
    area.reduce (12, 0);

    const int W = getWidth();
    prev.setBounds (246, 20, 24, 24);
    presetBox.setBounds (276, 18, 270, 28);
    next.setBounds (552, 20, 24, 24);
    initBtn.setBounds (588, 20, 46, 24);
    saveBtn.setBounds (640, 20, 50, 24);
    loadBtn.setBounds (696, 20, 50, 24);

    meter.setBounds (W - 170, 20, 82, 18);
    master.setBounds (W - 66, 2, 48, 60);

    auto moduleRow = area.removeFromTop (270);
    const int gap = 8;
    const int cardW = (moduleRow.getWidth() - gap * 4) / 5;
    for (int i = 0; i < 5; ++i)
    {
        modules[(size_t) i]->setBounds (moduleRow.getX() + i * (cardW + gap),
                                        moduleRow.getY(), cardW, moduleRow.getHeight());
    }

    area.removeFromTop (8);
    auto keyboardArea = area.removeFromBottom (104);
    keyboard.setBounds (keyboardArea.reduced (14, 6).withTrimmedTop (18));

    int whiteKeys = 0;
    for (int n = 24; n <= 96; ++n)
        if (! juce::MidiMessage::isMidiNoteBlack (n))
            ++whiteKeys;
    keyboard.setKeyWidth ((float) keyboard.getWidth() / (float) juce::jmax (1, whiteKeys));

    area.removeFromBottom (6);

    const int patchW = area.getWidth() * 58 / 100;
    auto leftCol = area.removeFromLeft (patchW);
    area.removeFromLeft (8);

    patchBay.setBounds (leftCol.removeFromTop (300));
    leftCol.removeFromTop (8);
    signalArea = leftCol;

    modPanel.setBounds (area);
}

//==============================================================================
void ACNAModularEditor::timerCallback()
{
    ++tick;
    meterL = juce::jmax (proc.engine.peakLeft(), meterL * 0.82f);
    meterR = juce::jmax (proc.engine.peakRight(), meterR * 0.82f);
    meter.setLevels (meterL, meterR);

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
