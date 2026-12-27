# Pin map

Teensy 4.1 + Teensy Audio Adaptor (Rev D/D2, Teensy 4.x pinout) +
PJRC/SparkFun 2.8" 320x240 ILI9341 display.

## Pins used by the Audio Shield (do not reuse)

| Function | Teensy 4.1 pins |
|---|---|
| I2S audio data + clocks (MCLK, BCLK, LRCLK, DIN, DOUT) | 7, 8, 20, 21, 23 |
| Audio control I2C (SDA, SCL) | 18, 19 |
| Optional volume pot (A1) | 15 |
| Audio Shield SD card CS | 10 |
| Audio Shield memory chip CS | 6 |
| Shared SPI bus (SD + memory chip) | 11 (MOSI), 12 (MISO), 13 (SCK) |

Pins 11, 12, 13 are a shared SPI bus. Other SPI devices can use it as long as
they have their own separate chip-select pin. The Audio Shield has pull-ups on
CS pins 10 and 6, so its SD card and memory chip stay deselected unless the
firmware drives those pins low.

## Display wiring (ILI9341 320x240, SPI, no touch)

| Display pin | Teensy 4.1 pin | Notes |
|---|---|---|
| VCC | VIN | Display needs 3.6-5.5 V |
| GND | GND | |
| CS | 22 | Free pin (was 10, which is Audio Shield SD CS) |
| RESET | 3.3V | Tied high; code uses `TFT_RST = 255` (was 8, Audio I2S RX) |
| D/C | 9 | Free pin |
| SDI / MOSI | 11 | Shared SPI (Audio Shield SD/flash) |
| SCK | 13 | Shared SPI |
| SDO / MISO | 12 | Shared SPI |
| LED / backlight | VIN through 100 ohm resistor | Check display board docs |

Why the original wiring was wrong:

- Pin 8 is Audio Shield I2S RX data (`DOUT` from codec). Using it as display
  reset fights the audio input.
- Pin 10 is the Audio Shield SD card chip select. Using it as display CS also
  selects the SD card on the shared SPI bus.

## Touch controller (optional, not used yet)

The XPT2046 touch controller shares the same SPI bus:

- T_CLK -> 13 (SCK), T_DIN -> 11 (MOSI), T_DO -> 12 (MISO)
- T_CS must NOT use pin 8 (Audio I2S RX). If touch is not used, tie T_CS high
  (3.3V) or use a free pin such as 14/16/17 and keep it high.
- T_IRQ is optional; 22 is now used by display CS, so use another free pin if
  touch interrupts are added later.

## Free pins on Teensy 4.1 with the Audio Shield

Available candidates include 0-5, 9, 14, 16, 17, 22, and the extra Teensy 4.1
pins 24-33 (verify what is physically accessible in the final enclosure).
Pins 9 and 22 are used by the display in the current firmware.
