# Architecture notes

## Hardware

- Teensy 4.1
- Teensy Audio Shield (SGTL5000 codec)
- ILI9341 320x240 SPI display
- 9V pedal power, 1/4" instrument input and outputs (final hardware plan TBD)

Pin map is intentionally deferred until the hardware baseline pass. The current
bring-up code's display pins conflict with the Audio Shield and must be fixed.

## Signal flow (target)

```
Instrument in ──► preamp/input ──► clean house output (analog split, no DSP)
                              └──► SGTL5000 line-in
                                     │
                                     ├─► dry monitor path
                                     └─► pitch detector (fundamental/note)
                                     └─► octave-down pitch shifter
                                                │
                       support gain = curve(note frequency, threshold, curve)
                                                │
                                     dry + support ─► limiter ─► monitor out
```

The octave-down shifter should keep running continuously and the curve should
control only the support mix level, avoiding switching glitches when a note
crosses the threshold.

## Firmware modules (planned under `firmware/src/app/`)

- `audio` — audio graph, codec setup, dry/support mix, limiter
- `pitch` — note/frequency detection with smoothing and hysteresis
- `support` — octave-down voice and threshold/curve gain computation
- `controls` — knobs/encoder input and calibration
- `settings` — persistent presets (threshold, curve, levels)
- `ui_bridge` — maps EEZ UI variables/actions to app state

Current `main.cpp` is the bring-up baseline; code will move into these modules as
each product feature is built, not as separate prototypes.

## UI

- EEZ Studio project lives in `ui/`.
- Generated LVGL C files live in `firmware/src/ui/` and are treated as read-only.
- Visual design: dark/brown/gold palette, 320x240 screens: main menu with meters,
  target frequency menu, wet/dry menu, transition curve menu, reset menu.
