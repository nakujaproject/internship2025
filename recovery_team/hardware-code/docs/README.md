# N4 Flight Software Documentation

Use these guides for active firmware operation and integration.

## Start Here

- [../README.md](../README.md) — project overview and source layout
- [../QUICKSTART.md](../QUICKSTART.md) — build, flash, monitor, and pre-flight setup
- [COMMUNICATION_ARCHITECTURE.md](COMMUNICATION_ARCHITECTURE.md) — MQTT, beacon, XBee, tasks, and commands

## Communications

- [XBEE_INTEGRATION.md](XBEE_INTEGRATION.md) — XBee wiring, configuration, and telemetry format
- [BEACON_CONFIGURATION.md](BEACON_CONFIGURATION.md) — ESP-NOW/beacon setup and RSSI
- [RSSI_TELEMETRY_INTEGRATION.md](RSSI_TELEMETRY_INTEGRATION.md) — RSSI collection and telemetry
- [mqtt-setup.md](mqtt-setup.md) — broker, WiFi, and MQTT topics
- [WiFiManager_BaseStation_Setup.md](WiFiManager_BaseStation_Setup.md) — base-station network configuration
- [beacon-setup.md](beacon-setup.md) — hardware and field testing for beacon mode

## Flight Safety and Logging

- [PYRO_CONTROL_SYSTEM.md](PYRO_CONTROL_SYSTEM.md) — ejection channels and PWM safety
- [PWM_CONFIG_COMMANDS.md](PWM_CONFIG_COMMANDS.md) — runtime PWM configuration commands
- [logging.md](logging.md) — SD-card and event logging
- [LOGGER_IMPROVEMENTS.md](LOGGER_IMPROVEMENTS.md) — logging implementation notes

## Archived Development Notes

Historical fix reports, ZUPT material, TODO lists, and editor backups are retained under
[../archive/development-history/](../archive/development-history/) and
[../archive/source-backups/](../archive/source-backups/). They are not active setup guides.
