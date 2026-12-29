---
project: bridgeable
lesson: 07
title: Noise Debugging Lessons
topics: [electrical_noise, common_ground, decoupling, debugging_methodology]
status: unread
updated: 2026-12-29
---

# Lesson 07: Noise Debugging Lessons

## Goal

Understand how the noise issues were investigated, what turned out to be true,
what remains open, and the debugging habits that helped.

## Big picture

Audio projects are sensitive to electrical coupling. A microcontroller and
display share power and ground with an analog codec, so fast display activity or
current pulses can show up as clicks or whine in headphones even when the audio
software is correct. Debugging means separating software causes from electrical
causes with controlled tests.

BridgeAble had two separate noise symptoms:

1. **Clicks whenever the screen updated** — still open; likely display
   power/ground/SPI coupling.
2. **Constant high-pitched squeal** — traced to speakers/headphones, not
   firmware; one pair of headphones was clean and another had at most a faint
   hint.

## Key terms

- **Coupling** — unwanted noise transferring from one circuit/path to another,
  often through shared power/ground or nearby wires.
- **Common-mode / ground noise** — voltage differences on ground paths that
  appear in an audio signal.
- **Decoupling** — local capacitors that smooth a supply and supply short
  current pulses.
- **Ground loop** — multiple ground paths between devices causing noise.
- **Isolation test** — removing/changing one variable at a time to find the
  source.

## Diagram

```text
Display SPI + backlight current
        │
        ├── shared VIN / GND ──► noise can couple into SGTL5000/headphones
        │
        └── SPI wires nearby audio wires ──► radiated coupling

Screen redraw ──► SPI traffic ──► clicks in monitor output
```

## What we tried and learned

### 1. Onboard LED / pin 13

The Teensy 4.1 LED is hardwired to pin 13, which was the default display SPI
clock. Every screen update toggled the LED. Moving the display to SPI1 (pins
26/27/1) and holding pin 13 off removed the LED toggling. It did **not** remove
the screen-update clicks, so the LED was only part of the story.

### 2. Display SPI speed and animation experiments

We tried lowering SPI from 30 MHz to 8 MHz, throttling meter updates to 20 Hz,
and disabling screen fade/roller animations. That hurt the look and feel and
didn't solve the noise, so those changes were reverted. The original
animations and 30 MHz SPI are back. This is a good reminder to keep
experiments isolated and revert what doesn't work when the user prefers the
original behavior.

### 3. Meter refresh

The input/output meters caused frequent display redraws. Meter updates are now
off by default to avoid constant refresh noise during performance. They can be
toggled at runtime with `meters on` / `meters off` for testing without a
rebuild.

### 4. High-pitched squeal

The high-pitched ring was initially suspected to be firmware or the display,
but testing with different headphones/speakers showed it was output-device
related. No audio-path code was ever changed for it. Diagnostic `mute` /
`unmute` commands remain in the firmware because they are useful for future
isolation tests.

### 5. Bench-supply test

An independent 5 V bench supply (500 mA limit) was tried on the display. It
turned on (white screen/glitches) but did not display correctly. Likely causes:

- Missing or poor **common ground** between bench supply, display, and Teensy.
- **Power sequence**: firmware initializes the display only once during boot; if
  the display powers up later, it can stay white.
- Wiring/polarity or the display/backlight still sharing another path.

Power isolation is still being investigated with help from someone with more
power experience.

## Current state

- Display on SPI1 with `ILI9341_t3n`, LED pin 13 held off.
- Original 30 MHz SPI and animations restored.
- Meter UI updates off by default; toggle with `meters on/off`.
- Screen-update clicks remain and are the main open hardware issue.
- High-pitched squeal was not firmware; likely speaker/headphone-specific.
- Clean house output, limiter, and final analog power are future work.

## Why we chose it / tradeoffs

- Keeping the display on SPI1 is still the right architecture even though it
  did not solve the clicks: it frees the Audio Shield SPI bus and pin 13/LED.
- Disabling only meter redraws keeps the UI responsive while removing the
  highest-frequency redraw source during performance.
- Runtime diagnostic commands let us test electrical fixes quickly instead of
  rebuilding firmware for every trial.

## Common gotchas

- Always verify with more than one output device before blaming firmware for
  whine.
- Separate power supplies still need a common ground reference for signals.
- Powering peripherals after boot can skip one-time initialization.
- Don't leave experimental changes (clock slowdowns, animation removal) in the
  final feel of the product if they don't actually solve the issue.
- Test one hypothesis at a time, and back up working states in git before
  hardware experiments.

## Check yourself

- Why did moving the display to SPI1 not eliminate the screen-update clicks?
- What two conditions are required for a separately powered display to work?
- Why did we keep the `mute` and `meters` serial commands?
- How would you test whether the click is caused by the backlight versus the
  display logic?

## Optional hands-on

Use `meters on`, listen for the constant refresh clicks, then `meters off` and
confirm the monitor output is quieter while the display stays static.
