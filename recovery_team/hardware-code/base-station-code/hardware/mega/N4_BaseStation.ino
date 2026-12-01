/**
 * N4 Base Station - Arduino Mega (Main Controller)
 * Version: 2.6 (UART Telemetry & Commands, Cleaned)
 *
 * Role: Central hub of the base station.
 *   - Receives CSV telemetry lines from the ESP32 over UART (Serial2)
 *   - Parses CSV telemetry and displays values across 4 switchable LCD pages
 *   - Sends commands to the ESP32 as plain newline-terminated strings over Serial2
 *   - Accepts commands from laptop USB Serial and a 4x3 keypad
 *
 * Buses:
 *   Serial2 (RX2/TX2) : UART link to ESP32, 115200 baud
 *   I2C (SDA20/SCL21) : used ONLY by the LCD (address 0x27)
 *
 * NOTE: The old I2C link to the ESP32 (32-byte request cap, chunked command
 *       sends, slave address 0x08) has been removed entirely. Telemetry and
 *       commands now travel as plain newline-terminated ASCII over UART,
 *       so there is no hard payload-size limit to work around.
 */

#include <Wire.h>
#include <Keypad.h>
#include <LiquidCrystal_I2C.h>

// ====== LCD (20x4, I2C - unrelated to ESP32 link) ======
LiquidCrystal_I2C lcd(0x27, 20, 4);

// ====== Keypad (4x3) ======
const byte ROWS = 4, COLS = 3;
char keys[ROWS][COLS] = {
  {'1','2','3'},
  {'4','5','6'},
  {'7','8','9'},
  {'*','0','#'}
};
byte rowPins[ROWS] = {51, 43, 41, 47};  // R0, R1, R2, R3
byte colPins[COLS] = {49, 53, 45};      // C0, C1, C2
Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);

// ====== GPIO: LEDs & Arm Switch ======
#define LED_ARMED      32   // RED   - rocket armed
#define LED_CONN       35   // GREEN - telemetry connection active
#define LED_DATA       34   // BLUE  - blinks on each data packet/command
#define ARM_SWITCH_PIN 30   // Safety arm switch (INPUT_PULLUP, LOW = armed)

// ====== UART link to ESP32 ======
#define ESP32_SERIAL   Serial2
#define ESP32_BAUD     115200

// ====== Telemetry Cache (29 fields) ======
struct TelemetryData {
  uint32_t record_number;
  uint8_t  operation_mode, state;
  float    ax, ay, az, pitch, roll;
  float    gx, gy, gz;
  float    latitude, longitude, gps_altitude;
  uint32_t gps_time;
  float    pressure, temperature;
  float    altitude_agl, velocity;
  uint8_t  drogue_pin_state, drogue_pin_engaged;
  uint8_t  main_chute_pin_state, main_chute_pin_engaged;
  float    battery_voltage, logic_rail_3v3_voltage;
  uint8_t  power_rail_low;
  int32_t  wifi_rssi;
  float    kalman_altitude, kalman_vertical_velocity;
};
TelemetryData telem;

// ====== State ======
bool     dataReceived      = false;
bool     rocketArmed       = false;
bool     connected         = false;
uint32_t packetsReceived   = 0;
uint32_t lastPacketTime    = 0;
const uint32_t CONN_TIMEOUT = 15000;

// LCD display pages (cycle with keypad '6')
enum DisplayPage { PAGE_MAIN=0, PAGE_ALT, PAGE_GPS, PAGE_PYRO, PAGE_COUNT };
DisplayPage currentPage = PAGE_MAIN;

// LCD refresh throttle
uint32_t lastLcdRefresh = 0;
const uint32_t LCD_REFRESH_MS = 300;

// Data LED blink
uint32_t dataLedOffTime = 0;
bool     dataLedOn      = false;
char     lastCommand[21] = "NONE";

// ====== Non-blocking line readers ======
// Serial2 (ESP32 telemetry) line buffer
#define ESP_LINE_BUF_SIZE 160
char     espLineBuf[ESP_LINE_BUF_SIZE];
uint8_t  espLineIdx = 0;

// Serial (laptop) command line buffer
#define LAPTOP_LINE_BUF_SIZE 64
char     laptopLineBuf[LAPTOP_LINE_BUF_SIZE];
uint8_t  laptopLineIdx = 0;

// ====== Forward Declarations ======
bool     parseCSV(const char* csv);
void     sendCommandToESP32(const char* cmd);
void     refreshLCD(bool forceAll);
void     handleKeypad();
void     pollLaptopSerial();
void     processLaptopCommand(char* cmd);
void     pollESP32Serial();
void     processTelemetryLine(char* csv);
void     updateLEDs();
void     printHelp();
void     logToLaptop(const char* prefix, const char* msg);
String   buildStatusString();

// ====== 29-Field CSV Parser ======
bool parseCSV(const char* csv) {
  if (!csv || csv[0] == '\0') return false;

  char buf[128];
  size_t len = strlen(csv);
  if (len >= sizeof(buf)) len = sizeof(buf) - 1;
  memcpy(buf, csv, len);
  buf[len] = '\0';

  char* sp = NULL;
  char* tok = strtok_r(buf, ",", &sp);
  int f = 0;

  while (tok && f < 29) {
    switch (f) {
      case  0: telem.record_number          = (uint32_t)strtoul(tok, NULL, 10); break;
      case  1: telem.operation_mode         = (uint8_t)  strtoul(tok, NULL, 10); break;
      case  2: telem.state                  = (uint8_t)  strtoul(tok, NULL, 10); break;
      case  3: telem.ax                     = atof(tok); break;
      case  4: telem.ay                     = atof(tok); break;
      case  5: telem.az                     = atof(tok); break;
      case  6: telem.pitch                  = atof(tok); break;
      case  7: telem.roll                   = atof(tok); break;
      case  8: telem.gx                     = atof(tok); break;
      case  9: telem.gy                     = atof(tok); break;
      case 10: telem.gz                     = atof(tok); break;
      case 11: telem.latitude               = atof(tok); break;
      case 12: telem.longitude              = atof(tok); break;
      case 13: telem.gps_altitude           = atof(tok); break;
      case 14: telem.gps_time               = (uint32_t)strtoul(tok, NULL, 10); break;
      case 15: telem.pressure               = atof(tok); break;
      case 16: telem.temperature            = atof(tok); break;
      case 17: telem.altitude_agl           = atof(tok); break;
      case 18: telem.velocity               = atof(tok); break;
      case 19: telem.drogue_pin_state       = (uint8_t)strtoul(tok, NULL, 10); break;
      case 20: telem.drogue_pin_engaged     = (uint8_t)strtoul(tok, NULL, 10); break;
      case 21: telem.main_chute_pin_state   = (uint8_t)strtoul(tok, NULL, 10); break;
      case 22: telem.main_chute_pin_engaged = (uint8_t)strtoul(tok, NULL, 10); break;
      case 23: telem.battery_voltage        = atof(tok); break;
      case 24: telem.logic_rail_3v3_voltage = atof(tok); break;
      case 25: telem.power_rail_low         = (uint8_t)strtoul(tok, NULL, 10); break;
      case 26: telem.wifi_rssi              = (int32_t)strtol(tok, NULL, 10); break;
      case 27: telem.kalman_altitude        = atof(tok); break;
      case 28: telem.kalman_vertical_velocity = atof(tok); break;
    }
    tok = strtok_r(NULL, ",", &sp);
    f++;
  }
  return (f == 29);
}

// ====== Send Command to ESP32 over UART ======
void sendCommandToESP32(const char* cmd) {
  ESP32_SERIAL.print(cmd);
  ESP32_SERIAL.print('\n');

  logToLaptop("CMD_SENT", cmd);
  strncpy(lastCommand, cmd, sizeof(lastCommand) - 1);
  lastCommand[sizeof(lastCommand) - 1] = '\0';
}

// ====== Handle one complete telemetry line from the ESP32 ======
void processTelemetryLine(char* csv) {
  if (parseCSV(csv)) {
    packetsReceived++;
    lastPacketTime = millis();
    dataReceived    = true;
    rocketArmed     = (telem.operation_mode == 1);
    connected       = true;

    // Trigger data LED blink
    digitalWrite(LED_DATA, HIGH);
    dataLedOn      = true;
    dataLedOffTime = millis() + 100;

    logToLaptop("TELEM_OK", csv);
  } else {
    logToLaptop("PARSE_FAIL", csv);
  }
}

// ====== Non-blocking poll of the ESP32 UART link ======
void pollESP32Serial() {
  while (ESP32_SERIAL.available()) {
    char c = ESP32_SERIAL.read();

    if (c == '\r') continue; // ignore CR, only act on LF

    if (c == '\n') {
      espLineBuf[espLineIdx] = '\0';
      if (espLineIdx > 0) {
        // Echo raw line to laptop for logging/debugging
        Serial.print("CSV:");
        Serial.println(espLineBuf);
        processTelemetryLine(espLineBuf);
      }
      espLineIdx = 0;
      continue;
    }

    if (espLineIdx < ESP_LINE_BUF_SIZE - 1) {
      espLineBuf[espLineIdx++] = c;
    } else {
      // Line too long - drop it and resync on the next newline
      espLineIdx = 0;
    }
  }
}

// ====== LED Update ======
void updateLEDs() {
  digitalWrite(LED_ARMED, rocketArmed ? HIGH : LOW);

  if (dataReceived && (millis() - lastPacketTime <= CONN_TIMEOUT)) {
    digitalWrite(LED_CONN, HIGH);
    connected = true;
  } else {
    digitalWrite(LED_CONN, LOW);
    connected = false;
  }

  if (dataLedOn && millis() >= dataLedOffTime) {
    digitalWrite(LED_DATA, LOW);
    dataLedOn = false;
  }
}

// ====== LCD Rendering ======
void lcdRow(uint8_t row, const char* str) {
  char padded[21];
  snprintf(padded, sizeof(padded), "%-20s", str);
  lcd.setCursor(0, row);
  lcd.print(padded);
}

void refreshLCD(bool forceAll) {
  uint32_t now = millis();
  if (!forceAll && (now - lastLcdRefresh < LCD_REFRESH_MS)) return;
  lastLcdRefresh = now;

  char line[21];

  switch (currentPage) {
    case PAGE_MAIN: {
      const char* connStr  = connected   ? "CONN"  : "----";
      const char* armedStr = rocketArmed ? "ARMED" : "SAFE ";
      snprintf(line, sizeof(line), "N4 %-4s %5s Pk%4lu", connStr, armedStr, (unsigned long)(packetsReceived % 10000));
      lcdRow(0, line);

      if (dataReceived) {
        snprintf(line, sizeof(line), "ALT%7.1fm V%5.1fm/s", telem.altitude_agl, telem.velocity);
      } else {
        snprintf(line, sizeof(line), "ALT  ------  ------");
      }
      lcdRow(1, line);

      if (dataReceived) {
        snprintf(line, sizeof(line), "BAT%4.1fV  RSSI%4ddBm", telem.battery_voltage, (int)telem.wifi_rssi);
      } else {
        snprintf(line, sizeof(line), "BAT  ----  RSSI ----");
      }
      lcdRow(2, line);

      snprintf(line, sizeof(line), "CMD: %s", lastCommand);
      lcdRow(3, line);
      break;
    }

    case PAGE_ALT: {
      lcdRow(0, "--- ALTITUDE PAGE --");
      if (dataReceived) {
        snprintf(line, sizeof(line), "AGL %9.2f m", telem.altitude_agl);
        lcdRow(1, line);
        snprintf(line, sizeof(line), "KLM %9.2f m", telem.kalman_altitude);
        lcdRow(2, line);
        snprintf(line, sizeof(line), "KVL %7.2f m/s", telem.kalman_vertical_velocity);
        lcdRow(3, line);
      } else {
        lcdRow(1, "No data");
        lcdRow(2, "");
        lcdRow(3, "");
      }
      break;
    }

    case PAGE_GPS: {
      lcdRow(0, "---   GPS PAGE   ---");
      if (dataReceived) {
        snprintf(line, sizeof(line), "LAT %10.6f", telem.latitude);
        lcdRow(1, line);
        snprintf(line, sizeof(line), "LON %10.6f", telem.longitude);
        lcdRow(2, line);
        snprintf(line, sizeof(line), "ALT %7.1fm T%6lu", telem.gps_altitude, (unsigned long)telem.gps_time);
        lcdRow(3, line);
      } else {
        lcdRow(1, "No GPS data");
        lcdRow(2, "");
        lcdRow(3, "");
      }
      break;
    }

    case PAGE_PYRO: {
      lcdRow(0, "--- PYRO PAGE    ---");
      if (dataReceived) {
        snprintf(line, sizeof(line), "DRG St%d En%d", telem.drogue_pin_state, telem.drogue_pin_engaged);
        lcdRow(1, line);
        snprintf(line, sizeof(line), "MAN St%d En%d", telem.main_chute_pin_state, telem.main_chute_pin_engaged);
        lcdRow(2, line);
        snprintf(line, sizeof(line), "3V3 %.2fV Rail%s", telem.logic_rail_3v3_voltage, telem.power_rail_low ? "LOW" : " OK");
        lcdRow(3, line);
      } else {
        lcdRow(1, "No data");
        lcdRow(2, "");
        lcdRow(3, "");
      }
      break;
    }
  }
}

// ====== Keypad Handler ======
void handleKeypad() {
  char key = keypad.getKey();
  if (!key) return;

  switch (key) {
    case '1':
      if (digitalRead(ARM_SWITCH_PIN) == LOW) {
        sendCommandToESP32("ARM");
      } else {
        logToLaptop("SAFETY", "ARM blocked - arm switch not engaged");
        lcd.setCursor(0, 3);
        lcd.print("ARM SWITCH OFF!     ");
      }
      break;
    case '2': sendCommandToESP32("DISARM"); break;
    case '3': sendCommandToESP32("RESET"); break;
    case '4': sendCommandToESP32("MAIN_ON"); break;
    case '5': sendCommandToESP32("MAIN_OFF"); break;
    case '6':
      currentPage = (DisplayPage)((currentPage + 1) % PAGE_COUNT);
      lcd.clear();
      refreshLCD(true);
      break;
    case '7': sendCommandToESP32("DROGUE_ON"); break;
    case '8': sendCommandToESP32("DROGUE_OFF"); break;
    case '9': Serial.println(buildStatusString()); break;
    case '*': {
      static bool xbeeOnLocal = true;
      xbeeOnLocal = !xbeeOnLocal;
      sendCommandToESP32(xbeeOnLocal ? "XBEE_ON" : "XBEE_OFF");
      break;
    }
    case '0': printHelp(); break;
    case '#':
      lcd.clear();
      refreshLCD(true);
      break;
  }
}

// ====== Laptop command dispatch (shared logic) ======
void processLaptopCommand(char* cmd) {
  // trim leading/trailing whitespace in place
  while (*cmd == ' ' || *cmd == '\t') cmd++;
  size_t len = strlen(cmd);
  while (len > 0 && (cmd[len - 1] == ' ' || cmd[len - 1] == '\t')) cmd[--len] = '\0';
  if (len == 0) return;

  if (strcasecmp(cmd, "HELP") == 0) {
    printHelp();
    return;
  }
  if (strcasecmp(cmd, "STATUS") == 0) {
    Serial.println(buildStatusString());
    return;
  }
  if (strcasecmp(cmd, "PAGE") == 0) {
    currentPage = (DisplayPage)((currentPage + 1) % PAGE_COUNT);
    lcd.clear();
    refreshLCD(true);
    return;
  }

  // Ground-test commands require confirmation
  if (strcasecmp(cmd, "ERASE_FLASH") == 0) {
    Serial.println("[CONFIRM] Type ERASE_FLASH_CONFIRM to proceed.");
    return;
  }
  if (strcasecmp(cmd, "ERASE_FLASH_CONFIRM") == 0) {
    sendCommandToESP32("ERASE_FLASH");
    return;
  }
  if (strcasecmp(cmd, "START_SIM") == 0) {
    Serial.println("[CONFIRM] Type START_SIM_CONFIRM to proceed.");
    return;
  }
  if (strcasecmp(cmd, "START_SIM_CONFIRM") == 0) {
    sendCommandToESP32("START_SIM");
    return;
  }
  if (strcasecmp(cmd, "AUTO_ARM_ON") == 0) {
    Serial.println("[CONFIRM] Type AUTO_ARM_ON_CONFIRM to proceed.");
    return;
  }
  if (strcasecmp(cmd, "AUTO_ARM_ON_CONFIRM") == 0) {
    sendCommandToESP32("CMD_AUTO_ARM_ON");
    return;
  }
  if (strcasecmp(cmd, "AUTO_ARM_OFF") == 0) {
    sendCommandToESP32("CMD_AUTO_ARM_OFF");
    return;
  }

  sendCommandToESP32(cmd);
}

// ====== Non-blocking poll of laptop USB serial ======
void pollLaptopSerial() {
  while (Serial.available()) {
    char c = Serial.read();

    if (c == '\r') continue;

    if (c == '\n') {
      laptopLineBuf[laptopLineIdx] = '\0';
      if (laptopLineIdx > 0) {
        processLaptopCommand(laptopLineBuf);
      }
      laptopLineIdx = 0;
      continue;
    }

    if (laptopLineIdx < LAPTOP_LINE_BUF_SIZE - 1) {
      laptopLineBuf[laptopLineIdx++] = c;
    } else {
      laptopLineIdx = 0; // drop overlong line, resync on next newline
    }
  }
}

// ====== Helpers ======
void logToLaptop(const char* prefix, const char* msg) {
  Serial.print("[");
  Serial.print(prefix);
  Serial.print("] ");
  Serial.println(msg);
}

String buildStatusString() {
  char buf[128];
  snprintf(buf, sizeof(buf),
           "STATUS pkts=%lu armed=%s conn=%s alt=%.1f vel=%.1f bat=%.2f",
           (unsigned long)packetsReceived,
           rocketArmed ? "YES" : "NO",
           connected ? "YES" : "NO",
           telem.altitude_agl, telem.velocity, telem.battery_voltage);
  return String(buf);
}

void printHelp() {
  Serial.println("=== N4 Base Station Commands ===");
  Serial.println("ARM / DISARM / RESET");
  Serial.println("MAIN_ON / MAIN_OFF / DROGUE_ON / DROGUE_OFF");
  Serial.println("ERASE_FLASH (requires ERASE_FLASH_CONFIRM)");
  Serial.println("START_SIM (requires START_SIM_CONFIRM)");
  Serial.println("AUTO_ARM_ON (requires AUTO_ARM_ON_CONFIRM) / AUTO_ARM_OFF");
  Serial.println("STATUS / HELP / PAGE");
}

bool waitForESPPing(unsigned long timeoutMs) {
  String incomingData = "";
  unsigned long startTime = millis();

  // Keep checking until timeout is reached
  while (millis() - startTime < timeoutMs) {
    while (Serial2.available()) {
      char c = Serial2.read();
      
      // Ignore carriage returns and line feeds in the buffer stream
      if (c == '\r' || c == '\n') continue;
      
      incomingData += c;

      // Check if "PING" was received
      if (incomingData.indexOf("PING") != -1) {
        // Small delay to ensure any extra bytes clear out
        delay(10);
        while(Serial2.available()) { Serial2.read(); }
        
        // Respond with PONG
        Serial2.println("PONG");
        return true;
      }
    }
  }

  return false; // Timed out waiting for PING
}

// ====== SETUP ======
void setup() {
  Serial.begin(115200);
  ESP32_SERIAL.begin(ESP32_BAUD);
  Wire.begin(); // used only by the LCD

  pinMode(LED_ARMED,      OUTPUT);
  pinMode(LED_CONN,       OUTPUT);
  pinMode(LED_DATA,       OUTPUT);
  pinMode(ARM_SWITCH_PIN, INPUT_PULLUP);

  digitalWrite(LED_ARMED, LOW);
  digitalWrite(LED_CONN,  LOW);
  digitalWrite(LED_DATA,  LOW);

  // Initialize LCD Screen
  lcd.init();
  lcd.backlight();
  lcd.clear();
  lcd.setCursor(0, 0); lcd.print("N4 Base Station v2.6");
  lcd.setCursor(0, 1); lcd.print("ESP32 link: UART");
  lcd.setCursor(0, 3); lcd.print("Connecting ESP32...");

  Serial.println("=== N4 Base Station (Mega) v2.6 ===");
  Serial.println("ESP32 link: UART (Serial2, 115200 baud)");
  Serial.println("Arduino booted. Waiting for ESP32 Handshake (PING)...");
  
  // Handshake Check
  if (waitForESPPing(8000)) {
    Serial.println("✅ ESP32 initialization success (Sent PONG)");
    digitalWrite(LED_CONN, HIGH); // Turn on connection LED
    lcd.setCursor(0, 3); lcd.print("ESP32 Link: OK     ");
  } else {
    Serial.println("❌ ESP32 initialization failure (Timeout)");
    digitalWrite(LED_CONN, LOW);
    lcd.setCursor(0, 3); lcd.print("ESP32 Link: FAIL   ");
  }

  delay(1000); // Short pause so the status line can be read on LCD
  refreshLCD(true);
}

// ====== MAIN LOOP ======
void loop() {
  pollESP32Serial();     // non-blocking: pulls in any complete telemetry lines
  pollLaptopSerial();    // non-blocking: pulls in any complete laptop commands

  handleKeypad();
  updateLEDs();
  refreshLCD(false);
}
