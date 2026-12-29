---
project: bridgeable
lesson: 06
title: UI, Controls, and Serial Console
topics: [lvgl, eez_studio, rotary_encoder, quadrature_encoding, serial_console, debouncing]
status: unread
updated: 2026-12-29
---

# Lesson 06: UI, Controls, and Serial Console

## Goal

Understand how the display UI, rotary encoder, and serial console connect to the
application state without hand-editing generated EEZ UI files.

## Big picture

The UI is designed in EEZ Studio and exported as LVGL C code. The firmware
treats those generated files as read-only. A small `ui_bridge` module configures
the generated widgets at runtime, maps widget actions to app state, and handles
navigation. The rotary encoder and serial console both feed the same `ui_bridge`
actions, so either can drive the UI during bring-up.

## Key terms

- **EEZ Studio** — visual UI builder; source project is
  `ui/Bridgable_ui.eez-project`.
- **LVGL** — embedded graphics library used by the generated UI.
- **Generated UI** — exported files in `firmware/src/ui/`; do not hand-edit.
- **UI bridge** — app module that configures widgets and implements actions.
- **Quadrature encoder** — two out-of-phase signals A/B that indicate direction
  and steps.
- **Serial console** — line-based command interface over USB serial at 115200.

## Diagram

```text
EEZ Studio project
        │ generate
        ▼
firmware/src/ui/  (generated, read-only)
        │
        ▼
   ui_bridge ◄──── controls (encoder A/B/switch)
        │  ▲
        │  └────── serial console (USB, 115200)
        ▼
  app settings + audio control loop
```

## How it works in this project

### Screens

The generated UI has five screens:

- Main menu with input/output meters
- Target frequency menu
- Wet / dry blend menu
- Transition curve menu
- Reset menu

The Tuner menu entry exists in the main roller but no tuner screen is built yet.

### `ui_bridge`

[`firmware/src/app/ui_bridge.cpp`](../firmware/src/app/ui_bridge.cpp) owns the
UI backing variables and runtime setup:

- Sets target-frequency slider range to **100-2000 Hz**
- Sets wet/dry slider range to **0-100%**
- Hides a leftover overlapping label from the generated design
- Syncs the transition-curve roller and shows only the selected curve graphic
  and line
- Implements main-menu navigation, back navigation, and reset
- Implements EEZ action hooks and variable getters/setters
- Writes meter segment opacities on all screens

### Encoder

[`firmware/src/app/controls.cpp`](../firmware/src/app/controls.cpp) reads the
encoder on pins 2 (A), 3 (B), and 4 (switch). Both A and B trigger interrupts and
use a Gray-code transition table so each full detent produces one step. The
switch is debounced; a short click and long press become separate events.

Controls:

- Rotate: move menu selection or change the current value
- Click: enter selected screen, confirm reset choice, or return to main
- Long press: return to main menu

### Serial console

The serial console is a bring-up tool for testing without the encoder. Commands
are line-based; the firmware accepts either `\r` or `\n` and echoes typed
characters. Type `h` for help.

Common commands:

| Command | Action |
|---|---|
| `t 500` | Set threshold Hz (100-2000) |
| `c 1` | Curve: 0 soft, 1 medium, 2 hard |
| `w 50` | Wet/dry percent (0-100) |
| `s 2` | Load screen 1-5 |
| `m` | Main screen |
| `+` / `-` | Rotate UI selection/value |
| `x` | Click current UI item |
| `b` | Back to main |
| `r` | Reset settings |
| `p` | Print state |
| `mute` / `unmute` | Mute or unmute headphone output |
| `meters on` / `meters off` | Enable/disable meter UI updates |

### Runtime meter switch

Meters are off by default because constant meter redraws caused audio clicks.
`metersEnabled` is a runtime flag; turning it off also clears meter lights on
all screens.

## Why we chose it / tradeoffs

- Keeping generated UI files untouched means the EEZ project stays the single
  source of truth and UI changes can be regenerated safely.
- Putting runtime fixes in `ui_bridge` handles mismatches without hand-editing
  generated code.
- A serial console made it possible to test UI/audio before the physical encoder
  was wired and lets us toggle diagnostics (`meters`, `mute`) without rebuilding.

## Common gotchas

- Do not hand-edit files in `firmware/src/ui/`; change the EEZ project and
  regenerate.
- Serial commands need a line ending; if a monitor sends only `\r` or only `\n`,
  commands can appear to do nothing. Firmware now accepts both.
- LVGL screen transitions fade over 200 ms; the fade causes many display
  redraws, which matters for the current display-noise issue.
- If the encoder turns the wrong way, swap A/B or set `kEncoderDirection = -1`.

## Check yourself

- Why are the generated UI files treated as read-only?
- What is the difference between a click and a long press on the encoder?
- How can you enable meters without changing firmware?

## Optional hands-on

Open the serial monitor and type `p` to print the current state, then use
`meters on`, `meters off`, and `mute`/`unmute` to observe each behavior.
