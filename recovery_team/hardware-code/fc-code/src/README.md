# Flight-Computer Source Modules

`main.cpp` owns firmware startup, queue creation, and FreeRTOS task registration.

## Active Modules

- `main.cpp` — boot sequence, global shared state, task orchestration, command and telemetry tasks.
- `pyro_control.cpp/h` — PWM configuration, arm/disarm operations, parachute deployment, and pyro timeout handling.
- `kalman_filter.cpp/h` — 1D/2D/3D filtering, ZUPT, and matrix state estimation.
- `communication_manager.cpp/h` — MQTT, beacon, and XBee mode selection and fallback.
- `espnow_beacon_transmitter.cpp/h` — ESP-NOW beacon frame transmission.
- `mpu.cpp/h` — MPU6050 sensor acquisition and attitude calculations.
- `wifi-config.cpp/h` — WiFiManager network setup and broker configuration.
- `ring_buffer.cpp/h` — recent-altitude ring buffer.
- `sd_logger.cpp/h` — SD-card telemetry persistence.
- `logger.cpp/h` — external-flash logging.
- `system_logger.cpp/h` — SPIFFS event logging.
- `data_types.h` — shared telemetry and sensor data structures.
- `states.h` — flight-state enumeration.

Subsystem modules receive existing global flight-computer state through interfaces and do not
change public variable names or configured thresholds.
