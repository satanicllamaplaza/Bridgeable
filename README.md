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

Current baseline is a cleaned-up bring-up firmware:

- Teensy 4.1 + Teensy Audio Shield (SGTL5000)
- ILI9341 320x240 display running the LVGL UI generated from EEZ Studio
- Mono line-in → headphone passthrough
- Live monophonic frequency detection on the serial monitor
- EEZ UI screens present with backing variable/action stubs

Not implemented yet:

- Octave-down support voice and transition-curve mixing
- Physical controls and preset storage
- Full UI variable/action wiring
- Correct display pin assignment (see Known issues)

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

- Display pins currently conflict with the Audio Shield: `TFT_RST` is on pin 8
  (Teensy 4 I2S RX data) and `TFT_CS` is on pin 10 (Audio Shield SD card CS).
  Pin assignments will be corrected and documented in the hardware baseline pass.
- EEZ generated UI currently has some mismatched variable bindings (string vs
  numeric getters) that will be fixed when the UI is wired to real app state.
- Audio effect (octave-down support voice), controls, and settings persistence are
  not built yet.

## Reference

- [Product definition](docs/product.md)
- [Architecture notes](docs/architecture.md)
- [Build and flash](docs/build-and-flash.md)
- Datasheets and proven passthrough reference code: `docs/reference/`
- [Teensy Audio Library](https://www.pjrc.com/teensy/td_libs_Audio.html)
- [EEZ Studio](https://www.envox.eu/studio/studio-introduction/)
