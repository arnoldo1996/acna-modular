# ACNA MODULAR

**A true node-and-cable modular synth.**

Place modules, drag cables between ports, and build the signal path yourself.
`v0.2.0` · VST3 + Standalone · Windows x64 · JUCE 8 / C++20

![ACNA MODULAR node canvas](docs/images/main.png)

---

## What it is

ACNA MODULAR is a monophonic modular voice on a free-form node canvas. Every module is a node;
every connection is a cable. There is no fixed filter chain and no hidden routing — if the audio
is not patched to OUTPUT, it is not heard.

The default patch is a complete subtractive voice:

```
KEY PITCH → VCO PITCH
KEY GATE  → ADSR GATE
VCO OUT   → VCF IN
VCF OUT   → VCA IN
ADSR ENV  → VCA CV
LFO CV    → VCF CUTOFF
VCA OUT   → OUTPUT IN
```

Cables are typed. **Red** carries audio, **blue** carries control voltage, **green** carries gate.
An output can fan out to many inputs; each input takes one cable. Cycles are rejected.

---

## Modules

| Node | Ports | Controls | What it does |
|---|---|---|---|
| **KEY** | PITCH, GATE, VEL out | Glide | Note pitch, gate and velocity from MIDI or the on-screen keyboard |
| **VCO** | Pitch, FM in → audio out | Wave, Tune, Fine, Level | Sine / saw / square / triangle oscillator |
| **NOISE** | audio out | Color | Pitched noise source |
| **VCF** | Audio, Cutoff CV, Res CV in → audio out | Mode, Cutoff, Res, Drive | State-variable low/high/band-pass filter |
| **VCA** | Audio, CV in → audio out | Level, CV amount | Amplifier with optional CV control |
| **ADSR** | Gate in → CV out | A, D, S, R | Envelope generator |
| **LFO** | CV out | Rate, Shape, Depth | Sine / triangle / saw / square / random |
| **ATT** | CV in → CV out | Amount, Offset | Bipolar attenuverter / offset |
| **MIX 4** | A–D audio in → audio out | A–D levels | Four-channel audio mixer |
| **DELAY** | Audio in → audio out | Time, Feedback, Mix | 30 ms–1.2 s delay |
| **REVERB** | Audio in → audio out | Size, Damp, Mix | Four-line FDN reverb |
| **OUTPUT** | Audio in | Level, Pan | Stereo output |

---

## Canvas

- **Add a module:** click one in the left palette, or right-click the canvas.
- **Patch:** drag from an output jack to an input jack. Invalid types and cycles are rejected.
- **Move:** drag a node by its header or empty body.
- **Edit:** drag a parameter bar; click a waveform/mode box to cycle it.
- **Remove:** select a node or cable and press Delete; right-click also works.
- **Presets:** four factory patches plus user `.acnamod` files in
  `Documents\ACNA MODULAR\Patches`.

![Classic Lead patch](docs/images/classic.png)

---

## Design

The interface is deliberately a **paper-and-ink instrument panel**, not a dark dashboard: a
warm paper canvas, hairline grid, black node headers, monospaced labels, vermillion audio cables
and ultramarine CV cables. No gradients, glow, glass or rounded cards.

---

## Install

Run the installer:

```
dist\ACNA_MODULAR_0.2.0_Setup.exe
```

| What | Where |
|------|-------|
| VST3 | `C:\Program Files\Common Files\VST3\ACNA MODULAR.vst3` |
| Standalone | `C:\Program Files\ACNA AUDIO\ACNA MODULAR\` |
| Patches | `Documents\ACNA MODULAR\Patches` |

Portable ZIP: `dist\ACNA_MODULAR_0.2.0_Windows_x64.zip`.

---

## Build

Requires Visual Studio 2022 (Desktop C++) and CMake. JUCE 8.0.6 is fetched automatically when a
local `JUCE/` tree is absent.

```powershell
.\scripts\package.ps1              # configure, build, test, ZIP, installer, hashes
.\scripts\package.ps1 -SkipBuild   # package the current Release build
```

| Artefact | Path |
|---|---|
| Installer | `dist\ACNA_MODULAR_0.2.0_Setup.exe` |
| Portable ZIP | `dist\ACNA_MODULAR_0.2.0_Windows_x64.zip` |
| VST3 | `dist\ACNA MODULAR.vst3` |
| Standalone | `dist\ACNA MODULAR.exe` |

---

## Tests

```powershell
build\ACNA_MODULAR_TESTS_artefacts\Release\ACNA_MODULAR_TESTS.exe
```

The suite renders all four factory patches, a chain containing every node type, checks for
non-finite output, verifies cycle rejection and round-trips the graph state.

---

## Documentation

| Document | Contents |
|---|---|
| [Architecture](docs/01-architecture.md) | Graph model, audio thread, node state |
| [Modules](docs/02-modules.md) | Every node, port and parameter |
| [UI](docs/03-ui.md) | Canvas, cables, palette and paper theme |
| [Manual](docs/MANUAL.md) | Quick start and reference |

---

## Status

**0.2.0** is a working monophonic node modular. The graph, patching, presets, editor, installer and
standalone build are complete. Planned: polyphony, host-synced LFOs, per-node preset files,
MIDI learn, MPE and a macOS build.
