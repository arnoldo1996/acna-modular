# ACNA MODULAR — User Manual

**A node-and-cable modular synth.**

Version 0.5.0 · Instrument + FX · VST3 + Standalone · Windows x64

---

## 1. Install

Run `ACNA_MODULAR_0.2.0_Setup.exe`, or unpack `ACNA_MODULAR_0.2.0_Windows_x64.zip`.

| What | Where |
|------|-------|
| Instrument VST3 | `C:\Program Files\Common Files\VST3\ACNA MODULAR.vst3` |
| FX VST3 | `C:\Program Files\Common Files\VST3\ACNA MODULAR FX.vst3` |
| Standalones | `C:\Program Files\ACNA Audio\ACNA MODULAR\` |
| Patches | `Documents\ACNA Audio\MODULAR\Patches` |

---

## 2. First sound

1. Insert **ACNA MODULAR** on an instrument track (or open the standalone).
2. The default patch is already wired: KEY → VCO → VCF → VCA → OUTPUT, with ADSR → VCA CV and
   LFO → VCF CUTOFF.
3. Play the keyboard at the bottom or send MIDI.

Use **ACNA MODULAR** on an instrument track, or **ACNA MODULAR FX** on an audio track and add an
**INPUT** node to bring the track audio into the graph.

If you hear nothing, the signal path is broken. Check that **VCO OUT** reaches **VCF IN**,
**VCF OUT** reaches **VCA IN**, and **VCA OUT** reaches **OUTPUT IN**.

---

## 3. Building a patch

### Add a module

- Click a row in **ADD MODULE** on the left, or
- Right-click an empty part of the canvas and choose a module.

### Patch a cable

Compatible inputs are highlighted with strong mustard rings and guide lines while you drag. Wrong signal types are not highlighted.

Drag from an **output jack** (right edge of a node) to an **input jack** (left edge). Red is audio,
blue is CV, green is gate. A cable that creates a loop or joins the wrong signal type is rejected.

### Move, edit, remove

| Action | Gesture |
|---|---|
| Move a node | Drag its header or empty body |
| Change a value | Drag a parameter bar |
| Shape an envelope | Drag inside the ADSR display |
| Load a sample | Click the SAMPLER waveform, then choose a WAV/AIFF/FLAC |
| Cycle a waveform / mode | Click the boxed value |
| Select | Click a node or cable |
| Delete | Select and press Delete, or right-click |
| Close menu | Esc |

---

## 4. Modules

| Module | Use |
|---|---|
| **KEY** | Pitch, gate and velocity from MIDI; glide |
| **VCO** | Sine/saw/square/triangle oscillator with pitch and FM inputs |
| **NOISE** | Pitched noise source |
| **VCF** | LP/HP/BP filter with cutoff and resonance CV |
| **VCA** | Audio amplifier with CV control |
| **ADSR** | Envelope from a gate |
| **LFO** | Free-running modulation source |
| **ATT** | Attenuverter/offset for CV |
| **MIX 4** | Four-input audio mixer |
| **DELAY** | 30 ms–1.2 s delay |
| **REVERB** | Four-line reverb |
| **OUTPUT** | Level and pan; only this node reaches the speakers |
| **ABYSS** | Morphing wavetable-style oscillator |
| **FRACTURE** | Two-operator FM oscillator |
| **MUTANT** | Three-saw stack |
| **SUBCORE** | Sub oscillator |
| **DRIVE / CRUSH / TAPE** | Saturation, bitcrush, tape colour |
| **CHORUS / PHASER / FLANGER** | Modulation effects |
| **RESONATOR** | Tuned comb bank |
| **PARTICLE** | Granular cloud |
| **COMP** | Compressor |
| **INPUT** | External audio input (FX build) |
| **FREQ** | Ring frequency shifter |
| **PLUCK** | Karplus-Strong string |
| **S&H** | Sample and hold |
| **ENV F** | Envelope follower |
| **MULT** | CV multiple |
| **HYDRA** | Three-band filter bank |
| **QUANT** | Pitch quantiser |
| **SAMPLER** | WAV/AIFF/FLAC sampler with waveform view and load button |

Detailed parameters are in `docs/02-modules.md`.

---

## 5. A simple patch

```
KEY PITCH ──▶ VCO PITCH
VCO OUT   ──▶ VCF IN
VCF OUT   ──▶ VCA IN
VCA OUT   ──▶ OUTPUT IN

KEY GATE  ──▶ ADSR GATE
ADSR ENV  ──▶ VCA CV

LFO CV    ──▶ VCF CUTOFF
```

Try ATT between LFO and CUTOFF to scale the movement. Add a second VCO into MIX 4 for a thicker
voice. Add DELAY before OUTPUT for space.

---

## 6. Patches

- **Factory:** Init Patch, Classic Lead, Percussion, Drone, FX Rack.
- **User:** `SAVE` writes a `.acnamod` file; `LOAD` opens one.
- The host project stores the whole graph and the master level.

---

## 7. Troubleshooting

| Problem | Fix |
|---|---|
| No sound | Trace the cables to OUTPUT; check the VCA CV source and ADSR sustain |
| Cable will not connect | Audio and CV ports are not interchangeable; check the port types |
| Cable disappears | An input accepts one cable; the new cable replaces the old one |
| Delay/reverb silent | Raise MIX; check the audio cable reaches the node |
| Patch lost | Save a `.acnamod`; host state stores it too |

---

## 8. Uninstall

Windows Settings → Apps → **ACNA MODULAR** → Uninstall. User patches in
`Documents\ACNA Audio\MODULAR` are kept.
