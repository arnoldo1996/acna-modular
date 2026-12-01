# ACNA MODULAR

**A semi-modular polysynth built from the ACNA DSP family.**

Eight voices, five swappable audio blocks, two LFOs, two envelopes and a 12-route patch bay.
`v0.1.0` · VST3 + Standalone · Windows x64 · JUCE 8 / C++20

![ACNA MODULAR main interface](docs/images/main.png)

---

## What it is

ACNA MODULAR is a playable polysynth with a fixed serial audio path and a fully patchable
modulation layer. Each of the five blocks can be swapped without changing the workflow:

```
SOURCE  →  FILTER  →  SHAPER  →  MOTION  →  SPACE  →  OUT
```

| Block | Options | What it contributes |
|---|---|---|
| **SOURCE** | ABYSS · FRACTURE · MUTANT · NOISE | Wavetable morph, 2-op FM, three-saw stack, pitched noise |
| **FILTER** | LP 12 · LP 24 · HP 12 · HP 24 · BP 12 | TPT state-variable filter with resonance and drive |
| **SHAPER** | CLEAN · FOLD · CRUSH · TAPE | Wavefolding, bit/sample-rate crush, tape saturation |
| **MOTION** | CHORUS · PHASER · FLANGER · PARTICLE | Modulated delay, all-pass phaser, through-zero-style flanger, granular cloud |
| **SPACE** | DELAY · REVERB · RESONATOR · WIDTH | Tempo-free delay, FDN reverb, tuned comb bank, mid/side width |

Each block has four performance controls whose labels change with the selected module.

---

## Patch bay

Every voice can be shaped by **12 modulation routes**:

- **Sources:** LFO 1, LFO 2, ENV 1, ENV 2, Velocity, Mod Wheel, Key Track, Random.
- **Destinations:** Pitch, Shape, Cutoff, Resonance, Shaper, Amp, Pan.
- **Depth:** bipolar −100 % to +100 % per route.

Routes are colour-coded by source and drawn as cables under each row. The default patch wires
ENV 2 → Cutoff, LFO 1 → Pitch and Velocity → Amp, so the Init patch already moves.

Two ADSR envelopes and two free-running LFOs (sine, triangle, saw, square, random) provide the
control layer. Glide is available for monophonic-style leads even though the engine is 8-voice.

---

## Screenshots

**Iron Root** — MUTANT source, LP 24 filter, TAPE shaper, CHORUS motion and DELAY space.

![Iron Root preset](docs/images/iron-root.png)

---

## Features

**Voice engine**
- 8-voice polyphony with voice stealing and glide
- 0 samples reported latency
- Per-voice filter, shaper and amplitude envelope
- Global motion and space processors after the voice sum
- On-screen 6-octave keyboard plus MIDI input; mod wheel support

**Modulation**
- 12 routes with source, destination and bipolar depth
- 2 LFOs with five shapes
- 2 ADSR envelopes (amp and modulation)
- Velocity, key tracking and per-note random sources

**Workflow**
- 8 factory patches: Init, Glass Garden, Iron Root, Noise Bloom, FM Bell, Tape Dusk, Prism Lead, Submerge
- User patches saved as `.acnamod` in `Documents\ACNA MODULAR\Presets`
- Host state save/restore
- Resizable interface, 1200 × 760 minimum

---

## Install

Run the installer:

```
dist\ACNA_MODULAR_0.1.0_Setup.exe
```

| What | Where |
|------|-------|
| VST3 | `C:\Program Files\Common Files\VST3\ACNA MODULAR.vst3` |
| Standalone | `C:\Program Files\ACNA AUDIO\ACNA MODULAR\` |
| Presets | `Documents\ACNA MODULAR\Presets` |

The portable ZIP is `dist\ACNA_MODULAR_0.1.0_Windows_x64.zip`.

---

## Build

Requires Visual Studio 2022 (Desktop C++) and CMake. JUCE 8.0.6 is fetched automatically when a
local `JUCE/` tree is absent.

```powershell
.\scripts\package.ps1              # configure, build, test, ZIP, installer, hashes
.\scripts\package.ps1 -SkipBuild   # package the current Release build
```

Or just build:

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

| Artefact | Path |
|---|---|
| Installer | `dist\ACNA_MODULAR_0.1.0_Setup.exe` |
| Portable ZIP | `dist\ACNA_MODULAR_0.1.0_Windows_x64.zip` |
| VST3 | `dist\ACNA MODULAR.vst3` |
| Standalone | `dist\ACNA MODULAR.exe` |

---

## Tests

```powershell
build\ACNA_MODULAR_TESTS_artefacts\Release\ACNA_MODULAR_TESTS.exe
```

The headless suite renders every source, filter, shaper, motion and space type, checks for
non-finite output and exercises the modulation matrix.

---

## Documentation

| Document | Contents |
|---|---|
| [Architecture](docs/01-architecture.md) | Voice, engine, audio path and threading |
| [Modules](docs/02-modules.md) | Every block, parameter and range |
| [UI](docs/03-ui.md) | Motion-console layout and interaction |
| [Manual](docs/MANUAL.md) | User-facing quick start and reference |

---

## Status

This is a **0.1.0 vertical slice**: the full signal path, patch bay, presets, editor and packaging
are working. Planned follow-ups: host-synced LFOs, per-route curve shaping, MPE, MIDI learn,
arbitrary audio patching, and a macOS build.
