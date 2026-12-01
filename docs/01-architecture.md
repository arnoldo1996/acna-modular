# 01 — Architecture

## 1. Signal path

```
MIDI / on-screen keyboard
        │
        ▼
  8 × Voice
  ┌──────────────────────────────────────────────┐
  │ SOURCE → FILTER → SHAPER → AMP → PAN         │
  │    ▲        ▲        ▲                        │
  │    └── 12-route modulation matrix ───────────┘│
  └──────────────────────────────────────────────┘
        │  stereo sum
        ▼
   MOTION (global) → SPACE (global) → master → out
```

The voice chain is per-note. MOTION and SPACE run once on the summed stereo signal, which keeps
the cost predictable and lets modulation target per-voice parameters.

## 2. Classes

| File | Responsibility |
|---|---|
| `Source/DSP/Engine.h/.cpp` | Voice, oscillators, filter, shaper, LFO, motion, space, routing |
| `Source/Core/Params.h/.cpp` | Parameter IDs, APVTS layout, engine snapshot |
| `Source/Core/PresetManager.*` | Factory/user patches, `.acnamod` files |
| `Source/Plugin/PluginProcessor.*` | Host glue, MIDI keyboard state, state save/load |
| `Source/Plugin/PluginEditor.*` | Layout, preset bar, signal-flow card, keyboard |
| `Source/UI/ModuleCard.*` | One swappable block with type picker and four knobs |
| `Source/UI/PatchBay.*` | 12 routes, cables, depth sliders |
| `Source/UI/ModPanel.*` | 2 LFOs and 2 ADSR envelopes |

## 3. Voice

`Voice::start()` resets phase state when free, records velocity and a per-note random value, and
triggers both envelopes. `Voice::render()` runs per sample:

1. Advance amp and mod envelopes.
2. Smooth glide toward the target note.
3. Evaluate the 12 routes into a `ModValues` struct.
4. Render the selected source at the modulated pitch.
5. Apply the SVF filter, shaper, amp envelope and pan.

Envelope and LFO rates are updated once per block. The modulation matrix is evaluated per sample
so audio-rate movement is smooth.

## 4. Engine

- 8 fixed voices with round-robin stealing.
- MIDI events are copied into a small vector and consumed at their sample positions.
- The global LFOs free-run; they are not host-synced in 0.1.
- `MOTION` and `SPACE` use preallocated buffers from `prepare()`.
- No allocation occurs in `processBlock`.

## 5. Modulation

```
source value × depth/100 → destination offset
```

Destinations accumulate before being clamped:

| Destination | Effect |
|---|---|
| Pitch | ±24 semitones |
| Shape | source morph / FM / detune / noise colour |
| Cutoff | ±4 octaves |
| Resonance | additive, clamped 0–1 |
| Shaper | additive, clamped 0–1 |
| Amp | multiplicative trim around 1.0 |
| Pan | additive, clamped −1…+1 |

`NONE` is a valid source/destination so unused routes are silent.

## 6. State

`APVTS` stores every parameter. Host state also carries the current preset name. User patches are
XML `.acnamod` files written to `Documents\ACNA MODULAR\Presets`.

## 7. Real-time contract

- All buffers allocated in `prepare()`.
- `MidiBuffer` iteration does not allocate beyond a small local vector.
- No locks, file I/O or UI calls from the audio thread.
- `ScopedNoDenormals` is active in `processBlock`.
