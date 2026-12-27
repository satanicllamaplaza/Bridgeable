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
                                     └─► octave-down support voice
                                                │
                       support gain = curve(note frequency, threshold, curve)
                                                │
                                     dry + support ─► limiter ─► monitor out
```

The octave-down shifter should keep running continuously and the curve should
control only the support mix level, avoiding switching glitches when a note
crosses the threshold.

## Firmware modules (under `firmware/src/app/`)

- `octave_down` — current mono zero-crossing sub-octave support voice
- `support_curve` — threshold/curve gain calculation for the support voice
- `audio` — planned audio graph, codec setup, dry/support mix, limiter
- `pitch` — planned note/frequency detection with smoothing and hysteresis
- `controls` — planned knobs/encoder input and calibration
- `settings` — planned persistent presets (threshold, curve, levels)
- `ui_bridge` — planned mapping of EEZ UI variables/actions to app state

Current `main.cpp` holds the bring-up audio graph and mixes the threshold/curve
controlled octave-down support voice into the monitor output. Modules will be
moved into `firmware/src/app/` as each product feature is built, not as
separate prototypes.

### Octave-down test voice

`AudioEffectOctaveDown` is a monophonic sub-octave divider: it detects rising
zero crossings of the input, measures the note period, and generates a
phase-locked triangle wave at half the input frequency. It is not a delay-line
pitch shifter, so it avoids the comb-filter/sideband artifacts that made the
first attempt sound like the wrong interval. The voice follows the input
envelope and gates off on silence; it is still a synth-like support tone rather
than a timbre-preserving pitch shift, which is fine for the assistive monitor
role.

The module also exposes the tracked input frequency to the control loop, so
support gain can respond within roughly one input period instead of waiting on
the slower `AudioAnalyzeNoteFrequency` analysis window.

### Support threshold and curves

`supportCurveGain()` treats the threshold frequency as the center of the
transition (50% support). The transition is measured in octaves around the
threshold:

| Curve | Half-width each side | Total transition |
|---|---|---|
| Soft (0) | 1.0 octave | 2.0 octaves |
| Medium (1) | 0.5 octave | 1.0 octave |
| Hard (2) | 0.25 octave | 0.5 octave |

Below the transition the support gain is 0; above it is 1. The gain is smoothed
before updating the monitor mixer wet channel. The dry monitor path stays at a
fixed level for now. The firmware test default is 500 Hz threshold with the
medium curve so guitar notes cross the threshold.

## UI

- EEZ Studio project lives in `ui/`.
- Generated LVGL C files live in `firmware/src/ui/` and are treated as read-only.
- Visual design: dark/brown/gold palette, 320x240 screens: main menu with meters,
  target frequency menu, wet/dry menu, transition curve menu, reset menu.
