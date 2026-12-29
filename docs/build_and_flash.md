# Build and flash

## Prerequisites

- PlatformIO Core (with Teensy platform support installed)
- Teensy 4.1 connected over USB

## Build

```
cd firmware
pio run
```

Libraries are pinned in `firmware/platformio.ini` for reproducible builds.

## Flash

```
cd firmware
pio run -t upload
```

## Serial monitor

115200 baud. The current baseline prints detected frequency and audio CPU/memory
statistics.

## UI regeneration

1. Open `ui/Bridgable_ui.eez-project` in EEZ Studio.
2. Export/generate to `firmware/src/ui/`.
3. Do not edit files in `firmware/src/ui/` by hand.

Build flags already include `-Isrc/ui` so the generated headers resolve from
`firmware/src/main.cpp`.
