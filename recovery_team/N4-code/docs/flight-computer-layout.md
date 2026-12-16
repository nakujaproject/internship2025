# Flight Computer Project Layout

The PlatformIO project in this directory is the firmware uploaded to the N4 flight computer.

## Active Build Inputs

- `platformio.ini` — authoritative ESP32 build and upload configuration.
- `src/main.cpp` — flight-computer entry point and FreeRTOS task creation.
- `src/` — active sensors, state, communication, and logging implementations.
- `include/defs.h` — active pins, thresholds, communication flags, and hardware constants.
- `lib/` — project-owned libraries compiled by PlatformIO.

Only code included by `platformio.ini` should determine the uploaded flight-computer firmware.

## Development Support

- `test/` — flight-computer and beacon-transmitter test projects.
- `scripts/` — post-processing and maintenance utilities; these are not uploaded.
- `docs/` — active setup and architecture documentation.
- `log-data/` — captured flight logs and plots.
- `diagrams/` — architecture and state-machine generators.
- `archive/` — historical reports, backups, crash logs, and generated files.

## Code Moved Out

- Base-station firmware: `../../../N4-Basestation/firmware/`
- Base-station test rigs: `../../../N4-Basestation/test-rigs/`
- Flight-data recovery firmware and analysis: `../flight-data-recovery/`
