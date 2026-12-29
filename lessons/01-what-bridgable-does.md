---
project: bridgeable
lesson: 01
title: What BridgeAble Does
topics: [signal-flow, dry-wet-crossfade, threshold-frequency, transition-curve]
status: unread
updated: 2026-12-29
---

# Lesson 01: What BridgeAble Does

## Goal

Understand the problem BridgeAble solves and the overall signal flow from the
instrument to the performer's monitor.

## Big picture

Musicians with high-frequency hearing loss can miss upper-register notes even
though the audience hears them fine. BridgeAble gives the performer an extra
octave-down copy of the note as a support voice in their monitor. The audience
(or house) output is supposed to remain a clean copy of the instrument.

The performer controls three things:

- **Threshold frequency** — the note frequency where support is 50% on.
- **Transition curve** — how gradually support fades in around the threshold
  (soft, medium, or hard).
- **Wet/dry blend** — how much natural instrument versus octave support is heard
  in the monitor.

The support voice is not a second microphone or a backing track; it is generated
from the played note itself.

## Key terms

- **Dry** — the natural instrument signal.
- **Wet** — the octave-down support voice.
- **Threshold** — the centre frequency of the support transition.
- **Transition curve** — the shape of the fade-in around the threshold.
- **Monitor output** — what the performer hears.
- **House output** — what the audience hears; intended to be clean.

## Diagram

```text
Instrument (line in)
        │
        ▼
  SGTL5000 line-in
        │
        ├───────────────► clean house output (planned, not built yet)
        │
        ├──► frequency detection
        │
        ├──► dry monitor path ─────────────┐
        │                                  ├──► monitor mix ──► headphones
        └──► octave-down support voice ────┘
                     ▲
              threshold + curve + wet/dry
```

## How it works in this project

- The current firmware receives mono line-in through the Teensy Audio Shield.
- `AudioAnalyzeNoteFrequency` reports the detected note frequency on the serial
  monitor.
- `AudioEffectOctaveDown` generates a monophonic support voice one octave below
  the input.
- `supportCurveGain()` decides how strongly the support voice should be present
  for the current note frequency.
- `monitorMix` crossfades dry and wet into both headphone channels.
- The clean house output split is still a future hardware feature; current
  testing is monitor-only.

See [`firmware/src/main.cpp`](../firmware/src/main.cpp) and
[`docs/architecture.md`](../docs/architecture.md).

## Why we chose it / tradeoffs

- A monophonic instrument keeps pitch detection and the support voice simpler
  than a polyphonic pitch shifter would be.
- Support is added only to the monitor path so the audience hears the natural
  instrument.
- Wet/dry is a crossfade: at 100% wet the natural instrument is muted, for
  players who want only the support tone. If the note is below the curve's
  active range, 100% wet can therefore be silent.

## Common gotchas

- The threshold is not an on/off switch; it is the 50% point of the curve.
- At 50% wet the monitor contains equal amounts of dry and support only when the
  support curve is fully on. Below the transition, wet is near zero.
- The clean house output is a product requirement, not yet wired in the current
  prototype.

## Check yourself

- Why does the audience output stay clean while the performer hears support?
- What does moving the wet/dry slider to 100% do to the natural instrument?
- Why is the threshold described as the 50% point instead of the "start" point?

## Optional hands-on

Play a note above and below the threshold with the serial monitor open. Watch
`Support: ...%` change and compare it with what you hear in the headphones.
