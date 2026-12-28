# Wiring and pin map

Hardware: Teensy 4.1 + Teensy Audio Adaptor (Rev D/D2, Teensy 4.x pinout) +
PJRC/SparkFun 2.8" 320x240 ILI9341 SPI display.

## Power pins

- **VIN** is the Teensy's 5V rail. When powered over USB it supplies about 5V
  for peripherals. Do not connect raw 9V to VIN.
- **3.3V** is the logic-level supply; the display logic is 3.3V only.
- **GND** is common ground.
- Later, when running from a 9V pedal supply, regulate 9V down to 5V and feed
  that 5V to VIN and the display. Never feed 9V directly to VIN or the display.

## Pins used by the Audio Shield (do not reuse)

| Function | Teensy 4.1 pins |
|---|---|
| I2S audio data + clocks (MCLK, BCLK, LRCLK, DIN, DOUT) | 7, 8, 20, 21, 23 |
| Audio control I2C (SDA, SCL) | 18, 19 |
| Optional volume pot (A1) | 15 |
| Audio Shield SD card CS | 10 |
| Audio Shield memory chip CS | 6 |
| Shared SPI bus (SD + memory chip) | 11 (MOSI), 12 (MISO), 13 (SCK) |

Pins 11, 12, 13 are a shared SPI bus. Other SPI devices can share it as long as
they have their own separate chip-select pin. The Audio Shield has pull-ups on
CS pins 10 and 6, so its SD card and memory chip stay deselected unless firmware
drives those pins low.

## Display wiring (ILI9341 320x240, SPI, no touch)

| Display pin | Teensy 4.1 pin | Notes |
|---|---|---|
| VCC | VIN | Display needs 3.6-5.5 V |
| GND | GND | Common ground |
| CS | 22 | Free pin (was 10, which is Audio Shield SD CS) |
| RESET | 3.3V | Tied high; firmware uses `TFT_RST = 255` (was 8, Audio I2S RX) |
| D/C | 9 | Free pin |
| SDI / MOSI | 26 | SPI1 (kept off Audio Shield SPI0) |
| SCK | 27 | SPI1 (kept off pin 13 / onboard LED) |
| SDO / MISO | 1 | SPI1 |
| LED / backlight | VIN through resistor | See backlight note below |

Firmware pin defines in `firmware/src/main.cpp`:

```cpp
#define TFT_CS    22
#define TFT_DC     9
#define TFT_RST   255   // unused; reset tied to 3.3V
#define TFT_MOSI  26    // SPI1
#define TFT_SCLK  27    // SPI1
#define TFT_MISO   1    // SPI1
```

The display runs on **SPI1** via the `ILI9341_t3n` library (it selects the SPI
port from the MOSI/SCK/MISO pins). This keeps display clock off pin 13, which
is also the Teensy 4.1 onboard LED, and leaves SPI0 (11/12/13) for the Audio
Shield SD/flash chips.

### Onboard LED / pin 13 noise (resolved)

The Teensy 4.1 onboard LED is hardwired to **pin 13**, which was the display
SPI0 clock, so display traffic made it flicker and coupled clicks into the
headphones. With the display now on SPI1, pin 13 is free and `setup()` holds it
constant (`pinMode(13, OUTPUT); digitalWrite(13, TEENSY_LED_ON)`), so the LED
no longer toggles. `TEENSY_LED_ON` is `0` (LED off) by default; set it to `1`
to keep the LED lit as a power indicator.

If clicks ever return with heavy display activity, the next step is to reduce
display update traffic or add decoupling on the display/backlight supply.

### Residual screen-update noise

Moving the display to SPI1 and holding pin 13 off removed the LED toggling, but
clicks were still present on any screen update. That points to display
SPI/current/power coupling into the analog audio path rather than the LED.

Current firmware choice: input/output meter updates are off by default so
there are no constant meter redraws during performance; the UI still animates
and redraws on navigation/settings changes. Use the serial command `meters on`
to enable them for testing (and `meters off` to disable), then test power/ground
noise fixes without rebuilding.

Hardware checks:

- Keep the SPI1 wires (26/27/1) short and away from the audio input and
  headphone wiring; run a ground wire alongside them.
- Add bulk + bypass decoupling across the display VCC/GND near the display
  (for example 100-470 uF electrolytic plus 0.1 uF ceramic) and a 10-100 uF
  cap across Teensy VIN/GND.
- Power the display/backlight from a separate filtered 5V feed (or regulator)
  with a single star ground back to the Teensy, rather than sharing the
  Teensy 5V rail with the Audio Shield.
- Test with the backlight temporarily disconnected to see whether the noise
  is coming from display logic/SPI or from the backlight supply.

### Backlight resistor

Do **not** connect the display LED/backlight pin directly to VIN — it needs a
current-limiting resistor.

- 100 ohm is the PJRC-recommended value (full brightness).
- Anything roughly 100-470 ohm is safe; higher values just make it dimmer.
- Example substitutions: two 220 ohm in parallel (~110 ohm), or two 47 ohm in
  series (94 ohm).
- If the display module already has an onboard backlight resistor, follow that
  module's documentation instead.

### Why the original wiring was wrong

- Pin 8 is Audio Shield I2S RX data (`DOUT` from the codec). Using it as display
  reset fights the audio input.
- Pin 10 is the Audio Shield SD card chip select. Using it as display CS also
  selects the SD card on the shared SPI bus.

## Touch controller (optional, not used yet)

The XPT2046 touch controller should share the display's SPI1 bus if added
later:

- T_CLK -> 27 (SCK), T_DIN -> 26 (MOSI), T_DO -> 1 (MISO)
- T_CS must NOT use pin 8 (Audio I2S RX). If touch is not used, tie T_CS high
  (3.3V) or use a free pin such as 14/16/17 and keep it high.
- T_IRQ is optional; pin 22 is used by display CS, so use another free pin if
  touch interrupts are added later.

## Control input (clickable rotary encoder)

The firmware expects a quadrature rotary encoder with an integrated push
switch. The current build is wired for the **SparkFun Rotary Encoder -
Illuminated (RGB), COM-15141** (EC12-series, 24 detents per rotation).
Internal pull-ups are enabled in firmware, so no external resistors are
required for the encoder or switch.

The COM-15141 has two rows of pins:

- Bottom 3 pins: `A`, `C` (common), `B`
- Top 5 pins (LED/switch row): `1` = red LED cathode, `2` = green LED cathode,
  `3` = switch, `4` = blue LED cathode, `5` = switch/LED common

| COM-15141 pin | Teensy 4.1 pin | Notes |
|---|---|---|
| A (bottom) | 2 | Quadrature input, interrupt |
| B (bottom) | 3 | Quadrature input, interrupt |
| C (bottom center) | GND | Encoder common |
| 3 (top row) | 4 | Push switch, active low to GND |
| 5 (top row) | GND | Switch common; also LED common anode |
| 1, 2, 4 (top row) | not connected | RGB LED cathodes (unused for now) |

The RGB LED is not used yet. Because pin 5 is shared between the switch and
the LED common anode, using the LED later will require revisiting the switch
wiring (for example, common to 3.3V with an active-high switch input).

Controls:

- Rotate to move the main-menu selection or change the current value.
- Click to enter the selected screen, confirm a reset choice, or return to the
  main menu from a settings screen.
- Long press to return to the main menu from anywhere.
- If rotation moves the wrong way, swap the A/B wiring or flip
  `kEncoderDirection` in `firmware/src/app/controls.cpp`.

Until the encoder is wired, the serial monitor has a bring-up console; type
`h` for the command list.

## Free pins on Teensy 4.1 with the Audio Shield

Available candidates include 0, 5, 14, 16, 17, 24, 25, 28, 29, 30, 31, 32, 33
(verify what is physically accessible in the final enclosure). Pins 9, 22, 1,
26, and 27 are used by the display, and pins 2/3/4 are used by the encoder in
the current firmware.

## Wiring checklist

- [ ] Display VCC -> VIN
- [ ] Display GND -> GND
- [ ] Display CS -> pin 22
- [ ] Display RESET -> 3.3V
- [ ] Display D/C -> pin 9
- [ ] Display SDI/MOSI -> pin 26 (SPI1)
- [ ] Display SCK -> pin 27 (SPI1)
- [ ] Display SDO/MISO -> pin 1 (SPI1)
- [ ] Display LED/backlight -> VIN through resistor (100-470 ohm)
- [ ] Touch T_CS tied high or on a free pin (not pin 8) if touch is present
- [ ] Encoder A (bottom) -> pin 2
- [ ] Encoder B (bottom) -> pin 3
- [ ] Encoder C (bottom center) -> GND
- [ ] Encoder switch pin 3 (top row) -> pin 4
- [ ] Encoder pin 5 (top row) -> GND
- [ ] Encoder LED pins 1, 2, 4 -> not connected for now
- [ ] Audio Shield seated on Teensy 4.1
