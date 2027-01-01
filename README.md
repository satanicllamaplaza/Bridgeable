> **AI disclosure:** Built as part of my personal learning program with heavy AI assistance. [Read the full AI disclosure](AI_DISCLAIMER.md).

# BridgeAble

BridgeAble is an open-source assistive audio pedal for musicians with hearing loss
in the upper register, built around monophonic instruments (inspired by a concert
cellist who lost high-note hearing after a car accident).

The player sets a **threshold frequency** where their hearing starts to roll off and
selects a **transition curve** (soft, medium, or hard). The pedal analyzes the note
being played and, once it reaches the threshold, blends an octave-down copy of the
input into the performer's monitor output according to the curve. The house output
stays clean and unprocessed.

## Status

Hardware bring-up is verified on the real Teensy 4.1 setup:

- Teensy 4.1 + Teensy Audio Shield (SGTL5000)
- ILI9341 320x240 display running the LVGL UI generated from EEZ Studio
- Mono line-in → headphone monitor passthrough
- Live monophonic frequency detection on the serial monitor
- First octave-down test voice mixed into the monitor output
  (zero-crossing sub-octave divider, threshold/curve controlled)
- Threshold + soft/medium/hard transition curve shaping the support level
- UI controls wired to the app state: threshold slider, transition curve
  roller + curve graphics, wet/dry slider, main-menu navigation, reset
- Live input and output peak meters on every screen (off by default while
  display/power noise is investigated; toggle at runtime with `meters on` /
  `meters off` in the serial console)
- Dry/wet crossfade: 0% dry instrument only, 50% equal amounts, 100% octave
  support only
- Clickable rotary encoder input (pins 2/3/4) and a temporary serial console
  for testing before the physical control is wired
- Display moved to SPI1 (MOSI 26, SCK 27, MISO 1) so it no longer shares the
  Audio Shield SPI0 bus or pin 13 / the onboard LED (avoids LED-coupled clicks)

Not implemented yet:

- Clean house output split and final analog I/O
- Input/output volume controls wired to the audio path
- Output limiter and final level calibration
- Tuner screen
- Preset storage across power cycles

## Repository layout

```
firmware/            PlatformIO project — the one and only BridgeAble firmware
  platformio.ini
  lv_conf.h
  src/
    main.cpp
    app/             product modules (audio, controls, UI bridge, presets)
    ui/              EEZ Studio generated UI export — do not hand-edit
ui/                  EEZ Studio source project (single source of truth)
assets/              transition curve image assets
docs/                product, architecture, build notes, datasheets/reference
```

### Working with the UI

- Edit the design in `ui/Bridgable_ui.eez-project` using EEZ Studio.
- Export/generate directly into `firmware/src/ui/`.
- Do not hand-edit files in `firmware/src/ui/`; regenerate them from EEZ Studio.
- Runtime widget configuration and navigation live in `firmware/src/app/ui_bridge.cpp`.

## Bring-up controls

The physical control is the SparkFun Rotary Encoder - Illuminated (RGB),
COM-15141, wired as described in [docs/pinout.md](docs/pinout.md): encoder A
to pin 2, B to pin 3, C to GND, switch pin 3 to pin 4, and switch/common pin 5
to GND. Rotate to move the selection or change a value; click to enter/confirm
or return to the main menu; long press to return to the main menu.

Until the encoder is wired, the serial monitor can drive the UI and audio
settings. Type `h` for the command list:

```
t 500        set threshold Hz (100-2000)
c 1          curve: 0 soft, 1 medium, 2 hard
w 50         wet/dry amount (0-100)
s 2          load screen 1-5
+ / -        rotate UI selection/value
x            click current UI item
b            back to main menu
r            reset settings
p            print current settings
mute/unmute  mute or unmute headphones
meters on/off  enable/disable input/output meters
```

## Build and flash

Requires PlatformIO with Teensy support (see `docs/build_and_flash.md`):

```
cd firmware
pio run
pio run -t upload
```

Serial monitor runs at 115200 baud.

## Known issues / next up

- **Noise still present on any screen update, even after the pin 13/SPI1
  change.** The LED no longer toggles and pin 13 is held off, so the remaining
  coupling is display SPI/current/power related. Input/output meter updates
  are off by default (`meters on` toggles them at runtime) so the UI only
  redraws for navigation/settings changes. Display animations are restored.
  Next step is power/ground cleanup around the display (see
  [docs/pinout.md](docs/pinout.md#residual-screen-update-noise)).
- Test the wired UI controls, threshold/curve behavior, and meters on guitar.
  The firmware default threshold is 500 Hz with the medium curve.
- Wet/dry is now a crossfade: 0% dry only, 50% equal amounts of dry and
  octave support, 100% support only (no dry instrument). The octave support
  is still shaped by the threshold/transition curve.
- The EEZ target-frequency slider still has an old 10-20 kHz range and a
  leftover hidden label binding in the project; `ui_bridge.cpp` overrides the
  slider range and hides the leftover label at runtime, but the EEZ source
  should be cleaned up before the next UI export.
- The Tuner menu entry has no screen yet.
- Display pins are documented in [docs/pinout.md](docs/pinout.md) and verified
  on the hardware.
- Clean house output, output limiter, input/output volume wiring, and settings
  persistence are not built yet.

## Reference

- [Product definition](docs/product.md)
- [Architecture notes](docs/architecture.md)
- [Pin map and wiring guide](docs/pinout.md)
- [Build and flash](docs/build_and_flash.md)
- [Project lessons](lessons/README.md)
- Datasheets and proven passthrough reference code: `docs/reference/`
- [Teensy Audio Library](https://www.pjrc.com/teensy/td_libs_Audio.html)
- [EEZ Studio](https://www.envox.eu/studio/studio-introduction/)
