# N4 Hardware Code

This directory contains all hardware and software code belonging to the N4 recovery system.

## Directory Guide

- `fc-code/` — the PlatformIO flight-computer firmware uploaded to the rocket ESP32.
- `base-station-code/` — the React/Python ground-station application and base-station firmware.
- `field-tools/` — standalone recovery, analysis, and flight-data tools.
- `docs/` — the single active hardware documentation directory.
- `archive/` — flat storage for historical reports, legacy source, and backup files.

The active flight-computer build configuration is [`fc-code/platformio.ini`](fc-code/platformio.ini).
