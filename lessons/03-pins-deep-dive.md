---
project: bridgeable
lesson: 03
title: Pins Deep Dive
topics: [gpio, logic-levels, i2s, i2c, spi, interrupts, pull-up-resistors]
status: unread
updated: 2026-12-29
---

# Lesson 03: Pins Deep Dive

## Goal

Understand what Teensy pins are, what each pin in BridgeAble connects to, which
communication method it uses, and how those choices were made.

## Big picture

A microcontroller pin is a physical wire connection that can usually do several
different jobs. The same pin might be a plain digital input, an analog input, a
PWM output, or part of a hardware communication bus such as SPI, I2C, I2S, or
UART. The job is selected by the firmware and by the board's internal pin
multiplexer.

BridgeAble has three main pin groups:

1. **Audio Shield pins** — audio data, clocks, codec control, and the shield's
   own SD/flash SPI bus.
2. **Display pins** — SPI1 plus control lines.
3. **User input pins** — the rotary encoder.

## Key terms

- **Logic level** — the voltage that means 0 or 1. Teensy 4.1 uses 3.3 V logic.
  Do not apply 5 V to signal pins.
- **Input / output** — whether the pin reads a signal or drives one.
- **Pull-up / pull-down** — a weak resistor that holds a pin at a known level
  when nothing is driving it.
- **Interrupt** — a pin change that can trigger code immediately instead of
  waiting for the main loop to poll.
- **I2S** — digital audio bus: data plus bit clock and word/LR clock.
- **I2C** — two-wire control bus (SDA data, SCL clock) used for registers.
- **SPI** — higher-speed synchronous bus (MOSI, MISO, SCK, plus a chip select
  per device).
- **UART** — asynchronous serial transmit/receive (TX/RX).
- **PWM** — pulse-width modulation, used for dimming or simple pulses.

## Diagram

```text
Teensy 4.1
├── Audio Shield
│   ├── I2S audio:       7, 8, 20, 21, 23
│   ├── I2C codec ctrl:  18 (SDA), 19 (SCL)
│   ├── optional pot:    15 (A1)
│   ├── SD card CS:      10
│   ├── flash CS:        6
│   └── SPI0 SD/flash:   11 (MOSI), 12 (MISO), 13 (SCK)
├── ILI9341 display (SPI1)
│   ├── CS:              22
│   ├── D/C:             9
│   ├── MOSI:            26
│   ├── SCK:             27
│   ├── MISO:            1
│   └── RST:             3.3 V (firmware treats as unused)
├── Rotary encoder
│   ├── A:               2   (interrupt input, pull-up)
│   ├── B:               3   (interrupt input, pull-up)
│   └── switch:          4   (digital input, pull-up, active low)
└── Onboard LED:         13  (held off in firmware)
```

## How it works in this project

### Audio Shield pins

These pins are owned by the Teensy Audio Shield and must not be reused for
other peripherals.

| Function | Teensy pins | Purpose |
|---|---|---|
| I2S audio data + clocks | 7, 8, 20, 21, 23 | Digital audio between Teensy and SGTL5000 |
| I2C codec control | 18 (SDA), 19 (SCL) | Configure SGTL5000 registers |
| Optional volume pot | 15 (A1) | Analog input on the Audio Shield |
| SD card chip select | 10 | Selects the Audio Shield SD card |
| Memory chip select | 6 | Selects the Audio Shield flash chip |
| SPI0 bus | 11 (MOSI), 12 (MISO), 13 (SCK) | Shared by Audio Shield SD/flash |

Pins 11/12/13 are **not** the audio signal path. They are the Audio Shield's
SPI bus for its SD card and flash chip. The actual audio path is the I2S group
and the codec's analog input/output. Still, keeping other devices off the
Audio Shield's SPI bus avoids bus conflicts.

The Audio Shield has pull-ups on its chip-select pins 10 and 6, so its SD card
and flash stay deselected unless firmware drives those pins low.

### Display pins (SPI1)

The display uses SPI1 so it does not share the Audio Shield's SPI0 bus and does
not use pin 13.

| Display signal | Teensy pin | Notes |
|---|---|---|
| VCC | VIN | Display accepts 3.6-5.5 V |
| GND | GND | Must share ground with Teensy |
| CS | 22 | Chip select for the display |
| RESET | 3.3 V | Tied high; firmware uses `TFT_RST = 255` (unused) |
| D/C | 9 | Data/command select |
| SDI / MOSI | 26 | SPI1 data from Teensy to display |
| SCK | 27 | SPI1 clock |
| SDO / MISO | 1 | SPI1 data from display to Teensy |
| LED / backlight | VIN via resistor | Current-limited backlight |

Firmware defines these in [`firmware/src/main.cpp`](../firmware/src/main.cpp).
`ILI9341_t3n` automatically selects SPI1 based on the MOSI/SCK/MISO pins.

### Why pin 13 mattered

On the Teensy 4.1, the onboard LED is hardwired to pin 13. That was the default
SPI0 clock used by the display, so every screen update made the LED flicker and
could couple clicks into the audio. After moving the display to SPI1, pin 13 is
free and firmware holds it constant with `TEENSY_LED_ON` (default 0 = off).

### Encoder pins

The SparkFun COM-15141 illuminated encoder is a quadrature encoder with a push
switch.

| COM-15141 pin | Teensy pin | Notes |
|---|---|---|
| A (bottom) | 2 | Quadrature input, interrupt, internal pull-up |
| B (bottom) | 3 | Quadrature input, interrupt, internal pull-up |
| C (bottom centre) | GND | Encoder common |
| 3 (top row) | 4 | Push switch, active low to GND, pull-up |
| 5 (top row) | GND | Switch/common; also LED common anode |
| 1, 2, 4 (top row) | unused | RGB LED cathodes |

A and B are decoded as Gray-code quadrature on both edges, with one UI step per
detent. Pin 4 is debounced and detects short click versus long press. Using the
RGB LED later will require revisiting the shared common pin 5.

### Free pins

Available candidates with the Audio Shield fitted include 0, 5, 14, 16, 17, 24,
25, 28, 29, 30, 31, 32, and 33 (check accessibility in the final enclosure).

## Why we chose it / tradeoffs

- Audio Shield pins are reserved because the shield needs them.
- Displays were originally on SPI0 (11/12/13) to avoid extra pins, then moved
  to SPI1 to avoid pin 13/LED and the Audio Shield SD/flash bus.
- The encoder uses interrupt-capable pins 2/3 for reliable rotation; pin 4 is
  polled because a switch press does not need an interrupt.
- Encoder internal pull-ups avoid extra components; the encoder common and
  switch common tie to GND.
- Pin 15 is left free for the Audio Shield's optional volume pot.

## Common gotchas

- Never apply 5 V to a Teensy signal pin; the board is 3.3 V logic.
- Do not reuse pin 8 (audio data), pin 10 (SD CS), or pin 6 (flash CS).
- Pin 13 is the onboard LED; avoid using it as a clock if noise matters.
- `RESET` tied to 3.3 V means the display has no hardware reset from firmware;
  power sequencing matters when the display has a separate supply.
- If the encoder rotates the wrong direction, swap A/B or flip
  `kEncoderDirection` in `controls.cpp`.

## Check yourself

- What is the difference between the Audio Shield's I2S pins and its SPI pins?
- Why can the display share pin 13 with the onboard LED only at the cost of
  noise?
- Why is a pull-up needed on the encoder switch input?
- Which pins would you avoid for a new analog sensor, and why?

## Optional hands-on

Open [`docs/pinout.md`](../docs/pinout.md), pick any pin on the Teensy, and
explain: what is it connected to, is it an input or output, what communication
type is it, and what would break if it were reused?
