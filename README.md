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

Not implemented yet:

- Clean house output split and final analog I/O
- Wet/dry blend and volume controls wired to the audio path
- Physical controls and preset storage
- Full UI variable/action wiring

## Repository layout

```
firmware/            PlatformIO project — the one and only BridgeAble firmware
  platformio.ini
  lv_conf.h
  src/
    main.cpp
    app/             (planned product modules: audio, controls, presets)
    ui/              EEZ Studio generated UI export — do not hand-edit
ui/                  EEZ Studio source project (single source of truth)
assets/              transition curve image assets
docs/                product, architecture, build notes, datasheets/reference
```

### Working with the UI

- Edit the design in `ui/Bridgable_ui.eez-project` using EEZ Studio.
- Export/generate directly into `firmware/src/ui/`.
- Do not hand-edit files in `firmware/src/ui/`; regenerate them from EEZ Studio.

## Build and flash

Requires PlatformIO with Teensy support (see `docs/build-and-flash.md`):

```
cd firmware
pio run
pio run -t upload
```

Serial monitor runs at 115200 baud.

## Known issues / next up

- Test the threshold/curve behavior on guitar. The firmware default threshold
  is 500 Hz (medium curve) for testing; the EEZ target-frequency slider still
  has an old 10-20 kHz range and should be updated in EEZ Studio later.
- Display pins are documented in [docs/pinout.md](docs/pinout.md) and verified
  on the hardware.
- Wet/dry blend, input/output volume, and the transition-curve roller still
  need full UI/action wiring.
- EEZ generated UI currently has some mismatched variable bindings (string vs
  numeric getters) that will be fixed when the UI is wired to real app state.
- Clean house output, controls, and settings persistence are not built yet.

## Reference

- [Product definition](docs/product.md)
- [Architecture notes](docs/architecture.md)
- [Pin map and wiring guide](docs/pinout.md)
- [Build and flash](docs/build-and-flash.md)
- Datasheets and proven passthrough reference code: `docs/reference/`
- [Teensy Audio Library](https://www.pjrc.com/teensy/td_libs_Audio.html)
- [EEZ Studio](https://www.envox.eu/studio/studio-introduction/)
