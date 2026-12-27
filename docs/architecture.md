# Architecture notes

## Hardware

- Teensy 4.1
- Teensy Audio Shield (SGTL5000 codec)
- ILI9341 320x240 SPI display
- 9V pedal power, 1/4" instrument input and outputs (final hardware plan TBD)

Full wiring tables, power notes, and checklist are in `docs/pinout.md`.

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

## Firmware modules (under `firmware/src/app/`)

- `octave_down` — current mono octave-down test voice (delay-line pitch shifter)
- `audio` — planned audio graph, codec setup, dry/support mix, limiter
- `pitch` — planned note/frequency detection with smoothing and hysteresis
- `support` — planned threshold/curve gain computation for the support voice
- `controls` — planned knobs/encoder input and calibration
- `settings` — planned persistent presets (threshold, curve, levels)
- `ui_bridge` — planned mapping of EEZ UI variables/actions to app state

Current `main.cpp` holds the bring-up audio graph and mixes the continuous
octave-down test voice into the monitor output. Modules will be moved into
`firmware/src/app/` as each product feature is built, not as separate prototypes.

### Octave-down test voice

`AudioEffectOctaveDown` is a two-tap delay-line pitch shifter: delay taps sweep
from 512 to 1024 samples while a raised-cosine crossfade hides the tap resets.
This lowers the input by one octave with roughly 12-23 ms of latency. It is a
small, serviceable first voice; expect some chorus/comb coloring on guitar,
which can be refined after the threshold/curve behavior is in place.

## UI

- EEZ Studio project lives in `ui/`.
- Generated LVGL C files live in `firmware/src/ui/` and are treated as read-only.
- Visual design: dark/brown/gold palette, 320x240 screens: main menu with meters,
  target frequency menu, wet/dry menu, transition curve menu, reset menu.
