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
| SDI / MOSI | 11 | Shared SPI (Audio Shield SD/flash) |
| SCK | 13 | Shared SPI |
| SDO / MISO | 12 | Shared SPI |
| LED / backlight | VIN through resistor | See backlight note below |

Firmware pin defines in `firmware/src/main.cpp`:

```cpp
#define TFT_CS   22
#define TFT_DC    9
#define TFT_RST  255   // unused; reset tied to 3.3V
```

The `ILI9341_t3` constructor keeps the default hardware SPI pins
(MOSI 11, SCK 13, MISO 12).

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

The XPT2046 touch controller shares the same SPI bus:

- T_CLK -> 13 (SCK), T_DIN -> 11 (MOSI), T_DO -> 12 (MISO)
- T_CS must NOT use pin 8 (Audio I2S RX). If touch is not used, tie T_CS high
  (3.3V) or use a free pin such as 14/16/17 and keep it high.
- T_IRQ is optional; pin 22 is now used by display CS, so use another free pin
  if touch interrupts are added later.

## Control input (clickable rotary encoder)

The firmware expects a quadrature rotary encoder with an integrated push
switch (for example a KY-040 / EC11 module). Internal pull-ups are enabled in
firmware, so no external resistors are required.

| Encoder pin | Teensy 4.1 pin | Notes |
|---|---|---|
| A / CLK | 2 | Interrupt input, one step per detent |
| B / DT | 3 | Direction input |
| SW / push switch | 4 | Active low to GND |
| GND | GND | Common ground |
| + / VCC | 3.3V | Use 3.3V to keep the encoder outputs at logic level |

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

Available candidates include 0, 1, 5, 14, 16, 17, and the extra Teensy 4.1
pins 24-33 (verify what is physically accessible in the final enclosure).
Pins 9 and 22 are used by the display, and pins 2/3/4 are used by the encoder
in the current firmware.

## Wiring checklist

- [ ] Display VCC -> VIN
- [ ] Display GND -> GND
- [ ] Display CS -> pin 22
- [ ] Display RESET -> 3.3V
- [ ] Display D/C -> pin 9
- [ ] Display SDI/MOSI -> pin 11
- [ ] Display SCK -> pin 13
- [ ] Display SDO/MISO -> pin 12
- [ ] Display LED/backlight -> VIN through resistor (100-470 ohm)
- [ ] Touch T_CS tied high or on a free pin (not pin 8) if touch is present
- [ ] Encoder A/CLK -> pin 2
- [ ] Encoder B/DT -> pin 3
- [ ] Encoder SW -> pin 4
- [ ] Encoder GND -> GND
- [ ] Encoder +/VCC -> 3.3V
- [ ] Audio Shield seated on Teensy 4.1
