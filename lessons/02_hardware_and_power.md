---
project: bridgeable
lesson: 02
title: Hardware and Power
topics: [power_rails, common_ground, decoupling, power_sequencing]
status: unread
updated: 2026-12-29
---

# Lesson 02: Hardware and Power

## Goal

Know the main hardware blocks, how they are powered, and why grounds and supply
decoupling matter in an audio project.

## Big picture

BridgeAble is built around a Teensy 4.1 microcontroller with a Teensy Audio
Shield stacked on top. The Audio Shield supplies the analog input and headphone
output through an SGTL5000 codec. A 2.8" ILI9341 SPI display shows the UI, and a
clickable illuminated rotary encoder provides user input.

Power is simple on a bench but important in an audio product: the analog audio
path shares the same small system as the display, which can inject clicks and
whine if its current pulses share a noisy power or ground path.

## Key terms

- **Teensy 4.1** — the microcontroller board that runs the firmware.
- **Audio Shield / SGTL5000** — the codec board that handles line-in and
  headphone output and talks to the Teensy over I2S and I2C.
- **ILI9341** — the display controller, connected over SPI.
- **VIN** — the Teensy's ~5 V input/supply rail when powered from USB.
- **3.3V** — logic-level supply for the Teensy, Audio Shield, and display
  signals.
- **Common ground** — all devices must share a ground reference for signals to
  make sense and for audio to stay quiet.

## Diagram

```text
USB 5V ──► VIN ──┬──► Teensy 4.1 ──► 3.3V logic rail
                 │         │
                 │         ├──► Audio Shield (SGTL5000)
                 │         │        ├── line-in jack
                 │         │        └── headphone jack
                 │         │
                 │         └──► Display logic (VCC 3.6-5.5V allowed)
                 │                  └── backlight LED via resistor
                 │
                 └──► Display backlight through 100-470 ohm resistor
```

## How it works in this project

- The Teensy 4.1 runs the firmware and owns the audio graph and UI.
- The Teensy Audio Shield sits on the Teensy headers and uses its own I2S and
  I2C pins. See [`docs/pinout.md`](../docs/pinout.md) for the full pin list.
- The display is powered from VIN, but its SPI logic is 3.3 V and its
  backlight is fed through a current-limiting resistor from VIN.
- The encoder is passive: its A/B/switch contacts connect to Teensy pins with
  internal pull-ups; its RGB LED is not wired yet.
- Final product power is planned to be a 9 V pedal supply regulated down to
  5 V. Never feed 9 V directly to VIN or the display.

### Separate display power notes

An independent bench supply can power the display, but two rules are critical:

1. **Ground must still be common.** Bench `−` connects to display GND, and
   display GND must also connect to Teensy GND. Bench supplies are usually
   isolated, so they do not share ground through the mains.
2. **Power sequencing matters.** The firmware initializes the display once
   during `setup()`. Power the display first, then reset the Teensy. If the
   display powers up after boot, it can remain white because it missed its init
   commands.

Current issue: moving the display to SPI1 and holding the LED off did not remove
screen-update clicks, and an independent bench-supply test produced a white
screen. Power/ground isolation is still being investigated with hardware help.

## Why we chose it / tradeoffs

- The Teensy Audio Shield gives a known-good stereo codec and headphone amp
  with a library already available for Teensy.
- The display is on SPI1 to keep it off the Audio Shield's SPI0 bus and off pin
  13 (the onboard LED).
- The display's power and ground are still shared with the rest of the system
  in the current prototype, which is the suspected source of update noise.

## Common gotchas

- **All logic is 3.3 V.** Do not feed 5 V into Teensy signal pins. The display
  VCC can be 5 V, but its SPI/control pins connect to 3.3 V Teensy pins.
- Do not power the display backlight directly from VIN without a resistor.
- Ground is not optional even with a separate supply.
- A white screen often means the display never received init commands (reset or
  power sequence) or SPI has no common ground.
- The high-pitched squeal first blamed on firmware disappeared on other
  headphones and was traced to speakers/headphones, not the code.

## Check yourself

- Why must a separately powered display still share ground with the Teensy?
- What happens if the display is powered up after the Teensy finishes booting?
- Which pins belong to the Audio Shield and should not be reused?

## Optional hands-on

Trace the power path from USB 5 V to the display VCC, backlight resistor, and
Teensy 3.3 V rail. Mark which parts share a ground return path.
