---
project: bridgeable
lesson: 05
title: Feedback Voice and Support Curve
topics: [zero-crossing-detection, sub-octave-divider, envelope-follower, threshold-frequency, transition-curve, gain-smoothing]
status: unread
updated: 2026-12-29
---

# Lesson 05: Feedback Voice and Support Curve

## Goal

Understand how the octave-down support voice is generated and how the threshold
and transition curve decide its level.

## Big picture

BridgeAble does not use a sampled pitch shifter. It generates a simple
monophonic sub-octave voice from the input waveform: the input is conditioned,
zero crossings are detected, the note period is measured, and a triangle wave is
generated at half the detected frequency. The voice follows the input envelope
and gates off when the input is quiet.

The support curve converts the detected note frequency into a `0..1` gain. The
threshold frequency is the midpoint (50%) of that curve. The selected curve sets
how wide the transition is measured in octaves.

## Key terms

- **Fundamental frequency** — the note's main pitch frequency.
- **Zero crossing** — a point where the waveform crosses zero; a rising crossing
  once per cycle marks the note period.
- **Sub-octave divider** — a circuit/algorithm that outputs half the input
  frequency.
- **Envelope** — a smoothed measure of how loud the input is, used to gate the
  voice.
- **Octave** — a doubling or halving of frequency; one octave is a 2:1 ratio.
- **Half-width** — how far above/below the threshold the curve transitions.

## Diagram

```text
input samples
   │
   ├─► DC blocker ──► low-pass ──► envelope + zero-crossing detector
   │                                      │
   │                                period (samples)
   │                                      │
   │                          phase increment = 0.5 / period
   │                                      │
   └──────────────────────────► triangle wave at f/2
                                           │
                                           ▼
                                  octave-down output
```

## How it works in this project

### Octave-down voice (`firmware/src/app/octave_down.cpp`)

- A DC blocker keeps zero crossings centred.
- A gentle low-pass (`kDetectorAlpha = 0.3`) reduces high harmonics/noise on the
  detector input.
- An envelope follower with separate attack/release tracks input level.
- When the envelope is above the gate threshold, the detector waits for a
  negative swing then a positive swing (hysteresis) to find rising crossings.
- The interval between crossings is the input period. A phase increment of
  `0.5 / interval` produces a triangle wave at half the input frequency, phase
  locked to the input.
- Output level and tone gain are smoothed; the voice fades to silence when no
  note is active.
- The module exposes `noteFrequency()` so the control loop can react quickly
  without waiting for the slower note-frequency analyzer.

### Support curve (`firmware/src/app/support_curve.cpp`)

`supportCurveGain(noteFrequencyHz, thresholdHz, curveIndex)` computes:

```text
octaves = log2(noteFrequency / threshold)
gain = (octaves + halfWidth) / (2 * halfWidth)
gain is clamped to 0..1
```

Threshold is the 50% support point. Curve widths:

| Curve | Index | Half-width each side | Total transition |
|---|---|---|---|
| Soft | 0 | 1.0 octave | 2.0 octaves |
| Medium | 1 | 0.5 octave | 1.0 octave |
| Hard | 2 | 0.25 octave | 0.5 octave |

Defaults in this build: **500 Hz threshold**, **medium curve**, **50% wet/dry**.
The curve is applied to the wet side; the main loop smooths it with a 30 ms time
constant before changing mixer gain.

## Why we chose it / tradeoffs

- The first delay-line pitch shifter had comb-filter/sideband artifacts. A
  zero-crossing sub-octave divider is much cleaner for single notes, at the cost
  of being a synth-like support tone rather than a timbre-preserving shift.
- Measuring the transition in octaves makes the same curve shape useful across
  the instrument's range.
- Threshold as the 50% point makes the control intuitive: set it where support
  should be half on; the curve decides how sharp the transition is.

## Common gotchas

- The support voice is monophonic; polyphonic input will confuse the crossing
  detector.
- Very quiet input or noise near the gate threshold can make the voice flutter.
- A threshold set high and a hard curve can make 100% wet feel silent on low
  notes.
- `AudioAnalyzeNoteFrequency` and `octave1.noteFrequency()` are different
  sources; the control loop uses the octave voice's tracked frequency.

## Check yourself

- Why does the support voice output half the input frequency?
- Where on the curve is the threshold frequency?
- Which curve has the widest transition? Which feels most abrupt?
- Why is the support gain smoothed before updating the mixer?

## Optional hands-on

Open the serial monitor and try `c 0`, `c 1`, `c 2` while playing a note near
the threshold. Watch how the `Support: ...%` value changes.
