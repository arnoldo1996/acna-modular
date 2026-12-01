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
