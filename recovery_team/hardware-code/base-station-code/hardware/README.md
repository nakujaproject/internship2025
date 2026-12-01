# Base-Station Hardware Code

Upload one controller only as appropriate for the hardware being used.

## ESP32 — `esp32/base_station_esp32.cpp`

Upload this file to the base-station ESP32. It connects to XBee, Bluetooth, and
ESP-NOW; receives rocket telemetry; sends commands; and publishes results to the
USB/Bluetooth serial interfaces used by the computer.

Typical responsibilities:
- Read XBee UART telemetry.
- Receive ESP-NOW beacon telemetry.
- Send ARM/DISARM and PWM commands.
- Output processed telemetry and logs over USB and Bluetooth.

Do not upload this file to the Arduino Mega.

## Arduino Mega — `mega/N4_BaseStation.ino`

Upload `N4_BaseStation.ino` to the Arduino Mega. It is the local operator interface:

- Receives 29-field CSV telemetry from the ESP32 over `Serial2`.
- Parses packets and updates the I2C LCD pages.
- Sends commands to the ESP32 over `Serial2`.
- Reads keypad commands and laptop USB Serial commands.
- Controls the arm-state and telemetry LEDs.

Default UART link: ESP32 TX/RX to Mega `Serial2`, 115200 baud.

Do not upload the Mega sketch to the ESP32.
