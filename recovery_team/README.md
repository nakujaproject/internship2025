# Recovery Team

This directory contains the N4 recovery system's hardware and software work.

## Sections

| Section | Purpose |
|---|---|
| `N4-code/` | ESP32 and Arduino hardware implementations and setup documentation |
| `N4-code/fc-code/` | Flight-computer firmware; this is the PlatformIO code uploaded to the rocket ESP32 |
| `N4-code/base-station-code/` | Laptop dashboard, telemetry bridge, and base-station firmware |
| `N4-code/base-station-code/hardware/esp32/` | Code uploaded to the ground-station ESP32 |
| `N4-code/base-station-code/hardware/mega/` | Code uploaded to the ground-station Arduino Mega |
| `N4-code/field-tools/` | Standalone data-recovery and post-flight analysis tools |
| `N4-code/docs/` | Shared hardware setup and architecture documentation |
| `N4-code/archive/` | Historical reports and legacy source files |
| `test_code/` | Older standalone sensor, radio, and hardware experiments |

## Start by Subsystem

- **Rocket flight computer:** open `N4-code/fc-code/` and use `platformio.ini`.
- **Ground station:** open `N4-code/base-station-code/`, then read `SETUP.md`.
- **ESP32/Mega hardware:** open `N4-code/base-station-code/hardware/`.
- **Post-flight recovery:** open `N4-code/field-tools/`.
- **Architecture and setup:** open `N4-code/docs/`.
