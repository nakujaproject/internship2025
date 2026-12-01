# N4 Flight Computer Code

This is the PlatformIO project uploaded to the rocket flight computer.

Build and upload configuration: `platformio.ini`

```text
src/       Active firmware implementation
include/   Shared headers
lib/       Project-owned libraries
test/      Flight-computer and hardware tests
scripts/   Serial logging and analysis utilities
log-data/  Captured telemetry and plots
hardware/  Pin and wiring reference assets
diagrams/  Architecture and state-machine generators
```

Base-station firmware and test rigs are maintained in `../base-station-code/`.
