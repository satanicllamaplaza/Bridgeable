---
project: bridgeable
lesson: 04
title: Audio Path and Codec
topics: [audio-graph, i2s, sgtl5000, audio-mixer, gain-smoothing]
status: unread
updated: 2026-12-29
---

# Lesson 04: Audio Path and Codec

## Goal

Understand how audio flows through the Teensy Audio Library and SGTL5000, and
how the monitor mix is formed in firmware.

## Big picture

The Teensy Audio Shield's SGTL5000 codec converts the analog line-in signal to
digital audio and converts digital audio back to analog headphone output. The
Teensy Audio Library represents processing as a graph of `AudioStream` objects
connected by `AudioConnection` patch cords.

BridgeAble's graph has one input, several processing branches, one mixer, and
one stereo output. Audio is processed in fixed blocks by the audio library while
the main loop reads note information, updates mixer gains, and handles UI/input.

## Key terms

- **Codec** — the SGTL5000 chip that does analog-to-digital and
  digital-to-analog conversion.
- **Audio block** — a small chunk of samples processed at a time by the Audio
  Library.
- **Audio graph** — the network of inputs, effects, mixers, and outputs.
- **Mixer gain** — a per-input multiplier; 0 is silent, 1 is full scale (before
  clipping).
- **Headroom** — leaving enough level margin so signals do not clip.

## Diagram

```text
i2s1 (line-in)
  ├──► notefreq1 (frequency display)
  ├──► monitorMix input 0 (dry)
  ├──► octave1 ──► monitorMix input 1 (wet)
  └──► inputPeak (meter)

monitorMix (output 0)
  ├──► i2s2 left
  ├──► i2s2 right
  └──► outputPeak (meter)
```

## How it works in this project

### Audio objects

| Object | Role |
|---|---|
| `i2s1` | Receives digital audio from the SGTL5000 line-in |
| `notefreq1` | `AudioAnalyzeNoteFrequency` for serial frequency display |
| `octave1` | Custom zero-crossing octave-down support voice |
| `monitorMix` | `AudioMixer4` combining dry and wet |
| `i2s2` | Sends the monitor mix to both headphone channels |
| `inputPeak`, `outputPeak` | `AudioAnalyzePeak` meters |
| `sgtl5000_1` | Codec control: enable, line-in select, headphone volume |

### Patch cords

`patchCord1` feeds the line-in to `notefreq1`; `patchCord2` feeds dry to mixer
input 0; `patchCord3` feeds the octave voice; `patchCord4` feeds wet to mixer
input 1; `patchCord5`/`6` send the mixer to left and right outputs;
`patchCord7`/`8` feed the peak meters.

### Dry/wet gains

`loop()` calculates smoothed mixer gains:

```text
dryGain = 0.7 * (1 - wetPercent / 100)
wetGain = 0.7 * (wetPercent / 100) * supportGain
```

- `0%` wet: `dryGain = 0.7`, `wetGain = 0` → natural instrument only.
- `50%` wet: `dryGain = 0.35`, wet target is `0.35 * supportGain`.
- `100%` wet: `dryGain` fades to 0; `wetGain = 0.7 * supportGain`.

Both sides are smoothed with short time constants so changing settings does not
cause audible clicks. Support gain is smoothed separately with a 30 ms time
constant.

### Codec setup

`setup()` calls `AudioMemory(80)`, enables the SGTL5000, selects line-in, and
sets headphone volume to `0.5`. The `notefreq1` detector is started with
confidence threshold `0.15`.

### What is not built yet

- No separate clean house output path; current output is monitor only.
- No final output limiter or calibrated analog levels.
- Input/output volume UI values exist as UI backing variables but are not yet
  wired into the codec/audio gains.

## Why we chose it / tradeoffs

- The audio library graph makes it easy to keep the octave voice parallel to
  the dry path and crossfade at the mixer.
- A `0.7` max gain leaves headroom when dry and wet sum (up to 1.4 would clip at
  full-scale input, so final limiter is still planned).
- Using the codec's headphone amp keeps the prototype simple; final product
  monitoring may need a dedicated line/headphone driver.

## Common gotchas

- At 100% wet, if the support curve is off (note below the transition), there is
  no dry signal left to hear.
- Mixer gains should be smoothed; jumping directly causes clicks.
- The Audio Library processes audio independently of the main loop; long blocking
  work in the main loop can still cause UI lag or audio issues.
- `AudioAnalyzePeak` reading resets the stored peak; read it once per update.

## Check yourself

- What happens to the dry gain when wet/dry moves from 50% to 100%?
- Why is the wet gain multiplied by both wet/dry and `supportGain`?
- Which audio object actually produces the octave support signal?

## Optional hands-on

With a note playing, set wet/dry to 0%, 50%, and 100% from the serial console
and compare the monitor output. At 100% wet, try a note below the threshold.
