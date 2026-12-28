# BridgeAble Lesson Plan

BridgeAble is an assistive audio pedal for monophonic instruments. It detects
the played note, generates an octave-down support voice, and mixes that support
into the performer's monitor output according to a threshold frequency and
transition curve. The house output is intended to stay clean and unprocessed.

These lessons walk through the project as it stands now. They are meant to be
updated as the hardware and firmware evolve; they are not a line-by-line code
tour. The **pins** lesson is intentionally the deepest one.

## Suggested reading order

1. [What BridgeAble does](01-what-bridgable-does.md)
2. [Hardware and power](02-hardware-and-power.md)
3. [Pins deep dive](03-pins-deep-dive.md)
4. [Audio path and codec](04-audio-path-and-codec.md)
5. [Feedback voice and support curve](05-feedback-voice-and-curve.md)
6. [UI, controls, and serial console](06-ui-controls-and-serial.md)
7. [Noise debugging lessons](07-noise-debugging-lessons.md)
8. [Build, flash, and repository](08-build-flash-and-repo.md)

## Progress checklist

- [ ] 01 — What BridgeAble does
- [ ] 02 — Hardware and power
- [ ] 03 — Pins deep dive
- [ ] 04 — Audio path and codec
- [ ] 05 — Feedback voice and support curve
- [ ] 06 — UI, controls, and serial console
- [ ] 07 — Noise debugging lessons
- [ ] 08 — Build, flash, and repository

## Current state snapshot

- Teensy 4.1 + Teensy Audio Shield (SGTL5000) + ILI9341 display + illuminated
  rotary encoder.
- Working: line-in monitor path, frequency detection, octave-down support voice,
  threshold/curve control, wet/dry crossfade, UI navigation/settings, serial
  bring-up console.
- Display moved to SPI1 (pins 26/27/1) and the onboard LED on pin 13 is held
  off.
- Input/output meter updates are off by default and can be toggled at runtime
  with the serial command `meters on` / `meters off`.
- Open issue: screen-update noise in the audio output; power/ground isolation
  is being investigated.
- Not built yet: clean house output split, final analog I/O, input/output
  volume wiring, output limiter, tuner screen, persistent presets.

## Reference material

- Product definition: [`docs/product.md`](../docs/product.md)
- Architecture notes: [`docs/architecture.md`](../docs/architecture.md)
- Wiring and pin map: [`docs/pinout.md`](../docs/pinout.md)
- Build and flash: [`docs/build-and-flash.md`](../docs/build-and-flash.md)
- Lesson template: [`LESSON_PLAN_TEMPLATE.md`](../LESSON_PLAN_TEMPLATE.md)
