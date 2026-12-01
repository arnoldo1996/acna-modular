# ACNA MODULAR — User Manual

**Semi-modular polysynth.**

Version 0.1.0 · VST3 + Standalone · Windows x64

---

## 1. Install

Run `ACNA_MODULAR_0.1.0_Setup.exe`, or unpack `ACNA_MODULAR_0.1.0_Windows_x64.zip`.

| What | Where |
|------|-------|
| VST3 | `C:\Program Files\Common Files\VST3\ACNA MODULAR.vst3` |
| Standalone | `C:\Program Files\ACNA AUDIO\ACNA MODULAR\` |
| User patches | `Documents\ACNA MODULAR\Presets` |

If the DAW does not list the plugin, rescan VST3 folders.

---

## 2. First sound

1. Insert **ACNA MODULAR** on an instrument track.
2. Load **Glass Garden** from the patch menu.
3. Play the on-screen keyboard or a MIDI controller.
4. Turn **MOTION → MIX** up for chorus, or **SPACE → MIX** for reverb.
5. Open **PATCH BAY** routes to taste.

The Init patch is a clean ABYSS → LP 24 → VCA sound with three default modulation routes.

---

## 3. The five blocks

```
SOURCE → FILTER → SHAPER → MOTION → SPACE
```

| Block | What to try |
|---|---|
| **SOURCE** | ABYSS for wavetable movement, FRACTURE for FM bells, MUTANT for wide saws, NOISE for texture |
| **FILTER** | LP 24 for classic subtractive; BP 12 with high resonance for formants |
| **SHAPER** | FOLD for harmonics; CRUSH for lo-fi; TAPE for saturation |
| **MOTION** | CHORUS for width; PHASER for sweep; FLANGER for jet; PARTICLE for grain clouds |
| **SPACE** | DELAY for rhythm; REVERB for size; RESONATOR for tuned tails; WIDTH for mid/side |

Each block's four knobs relabel when you change its type.

---

## 4. Patch bay

Each row routes a **source** to a **destination** with a bipolar **depth**.

- Sources: LFO 1/2, ENV 1/2, Velocity, Mod Wheel, Key Track, Random, None.
- Destinations: Pitch, Shape, Cutoff, Resonance, Shaper, Amp, Pan, None.
- Negative depth inverts the movement.
- The default patch uses ENV 2 → Cutoff, LFO 1 → Pitch and Velocity → Amp.

The cable colour matches the source. Unused rows show NONE/NONE.

---

## 5. Envelopes and LFOs

- **ENV 1** is the amplitude envelope and also a modulation source.
- **ENV 2** is a dedicated modulation envelope.
- **LFO 1/2** free-run with Sine, Triangle, Saw, Square or Random shapes.
- **Glide** smooths pitch between notes.

---

## 6. Patches

- 8 factory patches: Init, Glass Garden, Iron Root, Noise Bloom, FM Bell, Tape Dusk, Prism Lead,
  Submerge.
- `SAVE` writes a `.acnamod` file; `LOAD` opens one.
- The host project stores the full plugin state.
- `INIT` returns to the default patch.

---

## 7. Troubleshooting

| Problem | Fix |
|---|---|
| No sound | Check master, amp envelope, filter cutoff and that a source is selected |
| No movement | Check route depth and that source/destination are not NONE |
| Clicks on note changes | Increase attack or enable glide |
| DAW cannot see the plugin | Rescan VST3s; confirm the bundle is in the shared VST3 folder |
| Patch missing after reinstall | User patches live in Documents and are not removed |

---

## 8. Uninstall

Windows Settings → Apps → **ACNA MODULAR** → Uninstall, or use the Start-menu shortcut.
User patches in `Documents\ACNA MODULAR` are kept.
