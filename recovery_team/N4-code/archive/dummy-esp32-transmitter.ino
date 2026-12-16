/**
 * N4 Dummy Rocket Simulator
 * Role: Transmits 29-field pseudo telemetry over UART to an XBee.
 *       Listens for incoming commands (ARM/DISARM) to test bidirectionality.
 */

#include <Arduino.h>
#include <HardwareSerial.h>

// ====== XBee Configuration ======
HardwareSerial XBeeSerial(1);
#define XBEE_RX   34  // Adjust to your physical wiring
#define XBEE_TX   32
#define XBEE_BAUD 115200

// ====== Telemetry Variables ======
uint32_t record_number = 0;
bool xbeeEnabled        = true;
uint8_t  operation_mode = 0; // 0 = Safe, 1 = Armed
uint8_t  state = 1;          // Example flight state (e.g., PAD)

float altitude_agl = 0.0;
float velocity = 0.0;
float battery_voltage = 8.4; // 2S Lipo simulator

uint32_t lastTransmitTime = 0;
const uint32_t TRANSMIT_INTERVAL_MS = 200; // 5Hz telemetry rate


bool checkXBeeConnection() {
  while (XBeeSerial.available()) XBeeSerial.read();
  delay(1050);
  XBeeSerial.print("+++");
  delay(1050);
  
  String response = "";
  unsigned long timeout = millis();
  while (millis() - timeout < 1000) {
    while (XBeeSerial.available()) response += (char)XBeeSerial.read();
  }
  
  XBeeSerial.print("ATCN\r");
  delay(100);
  while (XBeeSerial.available()) XBeeSerial.read();
  
  return (response.indexOf("OK") != -1);
}

void setup() {
  Serial.begin(115200);
  XBeeSerial.begin(XBEE_BAUD, SERIAL_8N1, XBEE_RX, XBEE_TX);
delay(7000);
    if (checkXBeeConnection()) {
    xbeeEnabled = true;
    Serial.println("     └─> [✓] XBee: CONNECTED & RESPONDING");
  } else {
    xbeeEnabled = false;
    Serial.println("     └─> [✗] XBee: FAILED");
  }
  
  Serial.println("Dummy Rocket Simulator Booted.");
}

void loop() {
  // 1. LISTEN FOR COMMANDS FROM BASE STATION
  if (XBeeSerial.available()) {
    String cmd = XBeeSerial.readStringUntil('\n');
    cmd.trim();
    if (cmd.length() > 0) {
      Serial.print("RX Command: ");
      Serial.println(cmd);
      
      // Update dummy state based on command
      if (cmd == "ARM") operation_mode = 1;
      else if (cmd == "DISARM") operation_mode = 0;
    }
  }

  // 2. TRANSMIT PSEUDO TELEMETRY (5 times per second)
  if (millis() - lastTransmitTime >= TRANSMIT_INTERVAL_MS) {
    lastTransmitTime = millis();
    record_number++;

    // Add some fake motion so you can see numbers update on the LCD
    altitude_agl += 0.5;  
    if (altitude_agl > 1000.0) altitude_agl = 0.0; // Reset after 1000m
    velocity = (operation_mode == 1) ? 150.5 : 0.0; // Show speed if armed
    battery_voltage -= 0.001; // Simulate battery drain

    // Build the 29-field CSV string
    char csv[256];
    snprintf(csv, sizeof(csv),
      "%lu,%u,%u,"                          // record, mode, state
      "0.12,0.05,9.81,0.0,0.0,0.0,0.0,0.0," // IMU (ax..gz)
      "-1.123456,36.987654,1500.0,%lu,"     // GPS (lat, lon, alt, time)
      "1013.25,25.0,%.2f,%.2f,"             // Baro (pres, temp, agl, vel)
      "0,0,0,0,"                            // Pyros (drogue, main)
      "%.2f,3.3,0,-65,"                     // Power & Comms (batt, 3v3, low, rssi)
      "%.2f,%.2f",                          // Kalman (alt, vel)
      
      record_number, operation_mode, state,
      millis(), altitude_agl, velocity,
      battery_voltage, altitude_agl, velocity
    );

    // Send to XBee (must end with newline for Base Station parser)
    XBeeSerial.println(csv);
    
    // Also print to laptop for monitoring
    Serial.print("TX: ");
    Serial.println(csv);
  }
}
