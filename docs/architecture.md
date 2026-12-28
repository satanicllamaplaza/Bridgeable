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
- `controls` — clickable rotary encoder input (pins 2/3/4)
- `ui_bridge` — runtime wiring of EEZ UI variables/actions/screens to app state
- `audio` — planned audio graph, codec setup, dry/support mix, limiter
- `pitch` — planned note/frequency detection with smoothing and hysteresis
- `settings` — planned persistent presets (threshold, curve, levels)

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
before updating the monitor mixer wet channel. The firmware test default is
500 Hz threshold with the medium curve so guitar notes cross the threshold.

### Dry/wet monitor mix and meters

The monitor mix is a crossfade between the natural instrument (dry) and the
octave support voice (wet):

- 0% wet: dry instrument only
- 50% wet: equal amounts of dry and support
- 100% wet: support tone only, with no dry instrument

Both sides share a 0.7 maximum gain so the combined monitor level stays safe;
the wet side is multiplied by the threshold/curve support gain. Dry and wet
gains are smoothed before reaching the mixer to avoid clicks.

`AudioAnalyzePeak` taps the mono line input and the monitor mixer output for
the on-screen input/output meters. The meter levels use a -48 dB to 0 dB scale
with fast attack and a 300 ms release, and `ui_bridge` lights the matching
segments on whichever screen is active. Meter UI updates are off by default
while display power/ground noise is investigated; use the serial command
`meters on` / `meters off` to test without rebuilding (constant meter redraws
were the main source of clicks).

## UI

- EEZ Studio project lives in `ui/`.
- Generated LVGL C files live in `firmware/src/ui/` and are treated as read-only.
- `ui_bridge` configures the generated widgets at runtime: target-frequency
  slider range (100-2000 Hz), wet/dry range, transition-curve roller and
  graphic visibility, main-menu navigation, back navigation, reset, and the
  input/output meter segment lights on every screen.
- `controls` reads the clickable rotary encoder (A=2, B=3, switch=4) and sends
  rotation/click/long-press events to `ui_bridge`.
- The same `ui_bridge` actions can be driven from the serial bring-up console
  while the physical encoder is not wired.
- Visual design: dark/brown/gold palette, 320x240 screens: main menu with meters,
  target frequency menu, wet/dry menu, transition curve menu, reset menu.
