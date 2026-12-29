---
project: bridgeable
lesson: 08
title: Build, Flash, and Repository
topics: [platformio, git, embedded-build-toolchain, eez-studio]
status: unread
updated: 2026-12-29
---

# Lesson 08: Build, Flash, and Repository

## Goal

Know how the project is organized, how firmware is built and flashed, and how to
work with the UI and extra lesson documents safely.

## Big picture

BridgeAble is one PlatformIO project under `firmware/`, with the EEZ Studio UI
source project under `ui/` and documentation/lessons at the repository root.
Libraries are pinned for reproducible builds. The generated UI files are treated
as build output: change the EEZ project and regenerate, never hand-edit.

## Diagram

```text
BridgeAble/
├── firmware/            PlatformIO project (only firmware)
│   ├── platformio.ini
│   ├── lv_conf.h
│   └── src/
│       ├── main.cpp
│       ├── app/         product modules
│       └── ui/          EEZ generated UI — do not hand-edit
├── ui/                  EEZ Studio project (UI source of truth)
├── docs/                product, architecture, pinout, build notes, references
├── lessons/             structured project lessons (this collection)
├── assets/              image assets
├── LESSON_PLAN_TEMPLATE.md
└── README.md
```

## How it works in this project

### Pinned libraries

`firmware/platformio.ini` pins:

- Teensy Audio library commit
- `ILI9341_t3n` commit for SPI1 display support
- LVGL 8.4.0

Pinning keeps builds reproducible; updating a library is a deliberate change.

### Build and flash

```bash
cd firmware
pio run
pio run -t upload
```

Serial monitor runs at **115200 baud**:

```bash
pio device monitor
```

### Modifying the UI

1. Open `ui/Bridgable_ui.eez-project` in EEZ Studio.
2. Change the design there.
3. Export/generate into `firmware/src/ui/`.
4. Runtime configuration and navigation changes go in
   `firmware/src/app/ui_bridge.cpp`.

Do not hand-edit generated files in `firmware/src/ui/`.

### Git workflow

- `main` is the cleaned product branch.
- `archive/tuner-prototype` stores older experimental work.
- Commit working states before hardware experiments; keep hardware and firmware
  changes separate so they can be reverted independently.

## Why we chose it / tradeoffs

- One firmware project avoids side prototypes and keeps the repo focused on the
  final product.
- Keeping the UI source and generated code separate allows visual iteration in
  EEZ Studio without editing generated C by hand.
- Lessons live in their own directory so they can grow with the project without
  mixing with reference docs.

## Common gotchas

- PlatformIO uses Python internally; if a helper environment can't run
  PlatformIO, run builds manually or ask the user to run them.
- Build output and IDE config (such as `opencode.json`) should stay ignored.
- A clean build does not mean hardware works; many issues live in power/ground
  wiring.
- Check `git status` before flashing or experimenting so changes are traceable.

## Check yourself

- Where is the single source of truth for UI layout?
- What files are safe to edit for runtime UI logic?
- Why are library commits pinned in `platformio.ini`?

## Optional hands-on

Run `git log --oneline -10` and identify which commits are feature work,
which are hardware/pin changes, and which are reverted experiments.
