# Recovery Team

This directory contains the N4 recovery system's hardware and software work.

## Sections

| Section | Purpose |
|---|---|
| `hardware-code/` | ESP32 and Arduino hardware implementations and setup documentation |
| `hardware-code/fc-code/` | Flight-computer firmware; this is the PlatformIO code uploaded to the rocket ESP32 |
| `hardware-code/base-station-code/` | Laptop dashboard, telemetry bridge, and base-station firmware |
| `hardware-code/base-station-code/hardware/esp32/` | Code uploaded to the ground-station ESP32 |
| `hardware-code/base-station-code/hardware/mega/` | Code uploaded to the ground-station Arduino Mega |
| `hardware-code/field-tools/` | Standalone data-recovery and post-flight analysis tools |
| `hardware-code/docs/` | Shared hardware setup and architecture documentation |
| `hardware-code/archive/` | Historical reports and legacy source files |
| `test_code/` | Older standalone sensor, radio, and hardware experiments |

## Start by Subsystem

- **Rocket flight computer:** open `hardware-code/fc-code/` and use `platformio.ini`.
- **Ground station:** open `hardware-code/base-station-code/`, then read `SETUP.md`.
- **ESP32/Mega hardware:** open `hardware-code/base-station-code/hardware/`.
- **Post-flight recovery:** open `hardware-code/field-tools/`.
- **Architecture and setup:** open `hardware-code/docs/`.
