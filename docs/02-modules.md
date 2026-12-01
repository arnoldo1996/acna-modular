# 02 — Node Reference

Every node has typed ports. Cables must join audio to audio or CV to CV.

## KEY

| Port | Direction | Type |
|---|---|---|
| PITCH | out | CV (1 V/oct, C4 = 0) |
| GATE | out | CV |
| VEL | out | CV |

Control: **GLIDE** (0–0.5 s). Last-note priority. The gate is high while any note is held.

## VCO

| Port | Direction | Type |
|---|---|---|
| PITCH | in | CV |
| FM | in | CV |
| OUT | out | Audio |

Controls: **WAVE** (sine, saw, square, triangle), **TUNE** (±24 st), **FINE** (±100 cents),
**LEVEL**. Pitch follows 1 V/oct; FM adds linear phase deviation.

## NOISE

Audio out. **COLOR** moves from a low-passed noise floor to a brighter noise band.

## VCF

| Port | Direction | Type |
|---|---|---|
| IN | in | Audio |
| CUTOFF | in | CV |
| RES | in | CV |
| OUT | out | Audio |

Controls: **MODE** (LP, HP, BP), **CUTOFF** (30 Hz–18 kHz), **RES**, **DRIVE**.
Cutoff CV is 4 octaves per unit; resonance CV is additive.

## VCA

| Port | Direction | Type |
|---|---|---|
| IN | in | Audio |
| CV | in | CV |
| OUT | out | Audio |

Controls: **LEVEL**, **CV AMT**. At CV AMT 100 % the input is gated by CV; at 0 % the VCA is open.

## ADSR

Gate in, envelope CV out. Controls: **A**, **D**, **S**, **R** (1 ms–5/8 s). The envelope retriggers
on a rising gate and releases on a falling gate.

## LFO

CV out. Controls: **RATE** (0.02–30 Hz), **SHAPE** (sine, triangle, saw, square, random),
**DEPTH** (0–1).

## ATT

CV in, CV out. **AMOUNT** is bipolar (−100…+100 %); **OFFSET** is bipolar. Useful for scaling an
LFO or adding a constant offset to a CV path.

## MIX 4

Four audio inputs (A–D) and one audio out. Each input has a level control. The sum is scaled to
avoid clipping.

## DELAY

Audio in/out. **TIME** (30 ms–1.2 s), **FEEDBACK**, **MIX**.

## REVERB

Audio in/out. **SIZE**, **DAMP**, **MIX**. Four feedback delay lines.

## OUTPUT

Audio in. **LEVEL**, **PAN**. Multiple OUTPUT nodes sum; only nodes connected to OUTPUT are heard.

## Default patch

```
KEY PITCH → VCO PITCH
KEY GATE  → ADSR GATE
VCO OUT   → VCF IN
VCF OUT   → VCA IN
ADSR ENV  → VCA CV
LFO CV    → VCF CUTOFF
VCA OUT   → OUTPUT IN
```


---

## ACNA module bank

The palette also includes these ACNA-family modules:

| Node | Ports | Controls | Character |
|---|---|---|---|
| **ABYSS** | Pitch, FM in → audio | Morph, Sub, Noise, Level | Wavetable-style morph oscillator with sub and noise |
| **FRACTURE** | Pitch, FM in → audio | FM Depth, Ratio, Feedback, Level | Two-operator FM oscillator |
| **MUTANT** | Pitch in → audio | Detune, Sub, Tone, Level | Three detuned saws |
| **SUBCORE** | Pitch in → audio | Octave, Wave, Level | Sine/triangle/square sub oscillator |
| **DRIVE** | Audio in → audio | Drive, Tone, Mix | Saturation |
| **CRUSH** | Audio in → audio | Bits, Downsample, Mix | Bit and sample-rate reduction |
| **TAPE** | Audio in → audio | Drive, Tone, Wow, Mix | Tape saturation and wow |
| **CHORUS** | Audio in → audio | Rate, Depth, Mix | Modulated delay chorus |
| **PHASER** | Audio in → audio | Rate, Depth, Feedback, Mix | Four-stage all-pass phaser |
| **FLANGER** | Audio in → audio | Rate, Depth, Feedback, Mix | Short modulated delay |
| **RESONATOR** | Audio in → audio | Tune, Decay, Mix | Three tuned comb resonators |
| **PARTICLE** | Audio in → audio | Rate, Size, Pitch, Mix | Granular cloud |
| **COMP** | Audio in → audio | Threshold, Ratio, Makeup | Dynamics compressor |

The VCO remains the straightforward oscillator; ABYSS, FRACTURE, MUTANT and SUBCORE provide the
ACNA oscillator flavours.


---

## Instrument / FX build

`ACNA MODULAR` is the instrument build. `ACNA MODULAR FX` is the effect build: it has a stereo
audio input and exposes it as an **INPUT** node. Add INPUT anywhere in the graph to process live
audio instead of the internal oscillators. Both builds share the same 33-module palette, graph,
presets and state format; the instrument simply hides the INPUT node.

## Latest nodes

| Node | Ports | Controls | Character |
|---|---|---|---|
| **INPUT** | audio out | — | External audio (FX build) |
| **FREQ** | Audio in → audio | Freq, Mix | Ring frequency shifter |
| **PLUCK** | Pitch, Gate in → audio | Decay, Bright, Level | Karplus-Strong string |
| **S&H** | CV in, Trigger in → CV | Slew | Sample and hold |
| **ENV F** | Audio in → CV | Attack, Release, Gain | Envelope follower |
| **MULT** | CV in → A/B/C CV | — | Multiple |
| **HYDRA** | Audio in → audio | Low, Mid, High, Mix | Three-band filter bank |
| **QUANT** | CV in → CV | Scale, Root | Pitch quantiser |

## Clusters

| Cluster | Modules |
|---|---|
| **SRC** | KEY, VCO, NOISE, ABYSS, FRACTURE, MUTANT, SUBCORE, PLUCK, INPUT |
| **SHP** | VCF, DRIVE, CRUSH, TAPE, HYDRA |
| **MOD** | LFO, ADSR, ATT, S&H, ENV F, MULT, QUANT |
| **FX** | CHORUS, PHASER, FLANGER, DELAY, REVERB, RESONATOR, PARTICLE, FREQ, COMP |
| **UTL** | MIX 4, OUTPUT |


## SAMPLER

| Port | Direction | Type |
|---|---|---|
| PITCH | in | CV |
| GATE | in | CV |
| OUT | out | Audio |

Controls: **START**, **END**, **PITCH**, **LOOP** (one-shot / loop). Click the waveform area to
load a WAV, AIFF, FLAC or OGG file. The node draws the waveform and start/end markers.
