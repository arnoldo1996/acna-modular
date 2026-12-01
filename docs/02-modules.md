# 02 — Module Reference

## 1. SOURCE

| Type | Controls | Character |
|---|---|---|
| **ABYSS** | Tune, Morph, Sub, Noise | Sine → saw → square morph with sub and noise texture. The default wavetable voice. |
| **FRACTURE** | Tune, FM Depth, Ratio, Feedback | Two-operator FM bell/percussion; feedback adds edge. |
| **MUTANT** | Tune, Detune, Sub, Mix | Three detuned saws plus sub. Detune is bipolar around the root. |
| **NOISE** | Tune, Colour, Resonance, Level | Pitched noise bed; Colour moves from low-passed to high-passed noise. |

Tune is in semitones, ±24. All sources track the note and the modulation matrix.

## 2. FILTER

Five modes: **LP 12**, **LP 24**, **HP 12**, **HP 24**, **BP 12**.

| Control | Range | Notes |
|---|---|---|
| Cutoff | 20 Hz – 20 kHz | Modulated in octaves |
| Resonance | 0–1 | Q 0.5–15.5 |
| Drive | 0–1 | Pre-filter tanh, up to +18 dB of drive |
| Mix | 0–1 | Dry/wet |

24 dB modes cascade two TPT SVF stages.

## 3. SHAPER

| Type | Behaviour |
|---|---|
| **CLEAN** | Unity; useful when the source and filter are enough |
| **FOLD** | Sine wavefolder with drive |
| **CRUSH** | Bit depth and sample-rate reduction |
| **TAPE** | Soft saturation, tone control and bias |

Controls: Amount, Tone, Bias, Mix. Bias is centred at 50 %.

## 4. MOTION

| Type | Behaviour |
|---|---|
| **CHORUS** | Modulated stereo delay, 12–20 ms |
| **PHASER** | Four-stage all-pass phaser |
| **FLANGER** | Short modulated delay with feedback |
| **PARTICLE** | Eight-grain cloud over a 2 s buffer |

Controls: Rate, Depth, Feedback, Mix. Rate is 0.05–20 Hz; PARTICLE uses it as a grain-density
multiplier.

## 5. SPACE

| Type | Behaviour |
|---|---|
| **DELAY** | Stereo delay, 50 ms–1.5 s, tone damping |
| **REVERB** | Four-line FDN with size, decay and damping |
| **RESONATOR** | Three tuned combs at root, fifth and octave |
| **WIDTH** | Mid/side width control |

Controls: Time, Feedback, Tone, Mix. Labels change with type (SIZE/DECAY/DAMP for reverb,
TUNE/DECAY for resonator, WIDTH for width).

## 6. Envelopes

| Envelope | Controls | Use |
|---|---|---|
| **ENV 1** | A, D, S, R | Amplitude; also a modulation source |
| **ENV 2** | A, D, S, R | Dedicated modulation envelope |

Ranges: attack/decay/release 1 ms – 8 s (release to 12 s), sustain 0–100 %.

## 7. LFOs

Two free-running LFOs with **Sine, Triangle, Saw, Square, Random** shapes, 0.01–20 Hz.

## 8. Patch bay

12 routes. Each has a source, destination and bipolar depth.

**Sources:** LFO 1, LFO 2, ENV 1, ENV 2, Velocity, Mod Wheel, Key Track, Random, None.

**Destinations:** Pitch, Shape, Cutoff, Resonance, Shaper, Amp, Pan, None.

Default routes: ENV 2 → Cutoff (+35), LFO 1 → Pitch (+5), Velocity → Amp (+25).
