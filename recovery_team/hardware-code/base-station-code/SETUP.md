# N4 Base-Station Setup

## 1. Hardware Roles

| Hardware | Firmware | Role |
|---|---|---|
| ESP32 | `hardware/esp32/base_station_esp32.cpp` | Radio bridge, ESP-NOW, XBee, Bluetooth, command forwarding |
| Arduino Mega | `hardware/mega/N4_BaseStation.ino` | LCD/keypad/operator interface and UART telemetry display |
| Laptop | `start_basestation.py` | Dashboard, telemetry bridge, MQTT, map tiles, and CSV logging |

The ESP32 and Mega communicate over UART. The ESP32 can also communicate with
the laptop through USB/Bluetooth.

## 2. Install ESP32 Firmware

1. Open `hardware/esp32/base_station_esp32.cpp` in Arduino IDE or PlatformIO.
2. Select the ESP32 DevKit board.
3. Verify XBee pins, Bluetooth pins, and MAC addresses against the file.
4. Compile and upload.

Default serial configuration:

| Interface | Pins | Baud |
|---|---|---|
| USB Serial | USB | 115200 |
| XBee UART | RX 34, TX 32 | 115200 |
| Bluetooth UART | RX 16, TX 17 | 115200 |

## 3. Install Mega Firmware

1. Open `hardware/mega/N4_BaseStation.ino` in Arduino IDE.
2. Install `Keypad` and `LiquidCrystal_I2C`.
3. Select the Arduino Mega board.
4. Confirm LCD address `0x27`, keypad pins, LED pins, and `Serial2` UART settings.
5. Connect the ESP32 and Mega using a 115200-baud UART link.
6. Compile and upload to the Mega.

Use a common ground. Do not connect ESP32 5 V directly to Mega I/O unless the
boards' voltage requirements are handled safely.

## 4. Install Laptop Software

Run these commands from `base-station-code/`:

```powershell
npm install
py -m pip install pyserial paho-mqtt
```

On Linux:

```bash
npm install
python3 -m pip install pyserial paho-mqtt
```

Required external programs:
- Mosquitto MQTT broker
- TileServer-GL
- Node.js and npm
- Python 3

## 5. Offline Map

The launcher uses `/home/ncmutua/Documents/maps/kenya.mbtiles` by default on this
machine.

When `python start_basestation.py` starts, enter the map directory if prompted.
The setup flow will find `.mbtiles` files and ask for the filename if necessary.

You can skip prompts with environment variables:

```powershell
$env:N4_MAP_DIR="/home/ncmutua/Documents/maps"
$env:N4_MAP_FILE="kenya.mbtiles"
python start_basestation.py
```

On Linux:

```bash
export N4_MAP_DIR="$HOME/Documents/maps"
export N4_MAP_FILE="kenya.mbtiles"
python3 start_basestation.py
```

The MBTiles file remains outside the repository and is not committed.

## 6. Run the Base Station

From `base-station-code/`:

```powershell
python start_basestation.py
```

The launcher starts Mosquitto, TileServer-GL, Vite, the Node API, and the
Python telemetry bridge. Open `http://localhost:5173`.

For Bluetooth or a specific COM port:

```powershell
$env:N4_COM_PORT="COM12"
python start_basestation.py
```

For simulation mode:

```powershell
$env:N4_SIM="1"
$env:N4_SIM_RATE="20"
python start_basestation.py
```

## 7. Troubleshooting

- **Map tile 404/500:** verify the exact MBTiles filename and `maps/` location.
- **ESP32 not detected:** identify the COM port and set `N4_COM_PORT`.
- **Mega not showing telemetry:** verify TX/RX crossover, common ground, 115200 baud,
  and that the ESP32 emits newline-terminated CSV.
- **Mosquitto unavailable:** install/start Mosquitto and verify port 1883.
- **Dashboard unavailable:** confirm Vite and Node are running and open port 5173.
