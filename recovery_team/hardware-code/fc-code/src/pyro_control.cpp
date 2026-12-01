#include "pyro_control.h"

#include <ArduinoJson.h>
#include "defs.h"

bool parsePWMConfig(const char* jsonStr, PWMConfig& config) {
    JsonDocument doc;
    DeserializationError error = deserializeJson(doc, jsonStr);

    if (error) {
        debug("JSON parse error: ");
        debugln(error.c_str());
        return false;
    }

    config.vcc = doc["vcc"] | Vcc;
    config.drogue_voltage = doc["drogue_v"] | desiredDrogueV;
    config.main_voltage = doc["main_v"] | desiredMainV;
    config.drogue_duration_ms = doc["drogue_time"] | droguePWMDuration;
    config.main_duration_ms = doc["main_time"] | mainPWMDuration;

    if (config.vcc < 0 || config.vcc > 20.0f) {
        debugln("Invalid Vcc range (0-20V)");
        return false;
    }
    if (config.drogue_voltage < 0 || config.drogue_voltage > config.vcc) {
        debugln("Invalid drogue voltage");
        return false;
    }
    if (config.main_voltage < 0 || config.main_voltage > config.vcc) {
        debugln("Invalid main voltage");
        return false;
    }
    if (config.drogue_duration_ms < 100 || config.drogue_duration_ms > 60000) {
        debugln("Invalid drogue duration (100-60000ms)");
        return false;
    }
    if (config.main_duration_ms < 100 || config.main_duration_ms > 60000) {
        debugln("Invalid main duration (100-60000ms)");
        return false;
    }

    return true;
}

void applyPWMConfig(const PWMConfig& config) {
    Vcc = config.vcc;
    desiredDrogueV = config.drogue_voltage;
    desiredMainV = config.main_voltage;
    droguePWMDuration = config.drogue_duration_ms;
    mainPWMDuration = config.main_duration_ms;

    debug("PWM Config Updated: Vcc=");
    debug(Vcc);
    debug("V, Drogue=");
    debug(desiredDrogueV);
    debug("V (");
    debug(droguePWMDuration);
    debug("ms), Main=");
    debug(desiredMainV);
    debug("V (");
    debug(mainPWMDuration);
    debugln("ms)");
}

int computeDuty(float supply_voltage, float desired_voltage) {
    if (supply_voltage <= 0) return 0;
    float duty = desired_voltage / supply_voltage;
    duty = constrain(duty, 0.0f, 1.0f);
    return (int)(duty * 255);
}

bool isDrogueOn() {
    return drogueActive;
}

bool isMainOn() {
    return mainActive;
}

void arm_pyros() {
    digitalWrite(REMOTE_SWITCH, HIGH);
    vTaskDelay(pdMS_TO_TICKS(10));
}

void drogueChuteDeploy() {
    int duty = computeDuty(Vcc, desiredDrogueV);
    droguePWM.write(duty);
    drogueStartTime = millis();
    drogueActive = true;
    DROGUE_DEPLOY_FLAG = 1;
    debugln(String("DROGUE DEPLOYED (V=") + String(desiredDrogueV) +
            String("V, PWM=") + String(duty) + String("/255, Duration=") +
            String(droguePWMDuration) + String("ms)"));
}

void mainChuteDeploy() {
    int duty = computeDuty(Vcc, desiredMainV);
    mainPWM.write(duty);
    mainStartTime = millis();
    mainActive = true;
    MAIN_CHUTE_EJECT_FLAG = 1;
    debugln(String("MAIN CHUTE DEPLOYED (V=") + String(desiredMainV) +
            String("V, PWM=") + String(duty) + String("/255, Duration=") +
            String(mainPWMDuration) + String("ms)"));
}

void chutesInit() {
    pinMode(DROGUE_PIN, OUTPUT);
    pinMode(MAIN_CHUTE_EJECT_PIN, OUTPUT);
    pinMode(REMOTE_SWITCH, OUTPUT);
    ESP32PWM::allocateTimer(0);
    ESP32PWM::allocateTimer(1);
    droguePWM.attachPin(DROGUE_PIN, 1000, 8);
    mainPWM.attachPin(MAIN_CHUTE_EJECT_PIN, 1000, 8);
    droguePWM.write(0);
    mainPWM.write(0);
    g_pyro_pwm_ready = true;
}

void disarm_pyros() {
    digitalWrite(REMOTE_SWITCH, LOW);
    vTaskDelay(pdMS_TO_TICKS(10));
}

void armMainPyro() {
    mainPyroArmTime = millis();
    int duty = computeDuty(Vcc, desiredMainV);
    mainPWM.write(duty);
    mainStartTime = millis();
    mainActive = true;
    mainPyroArmed = true;
    MAIN_CHUTE_EJECT_FLAG = 1;
    debugln(String("MAIN PYRO ARMED (V=") + String(desiredMainV) +
            String("V, PWM=") + String(duty) + String("/255, Duration=") +
            String(mainPWMDuration) + String("ms)"));
}

void disarmMainPyro() {
    mainPWM.write(0);
    mainActive = false;
    mainPyroArmed = false;
    MAIN_CHUTE_EJECT_FLAG = 0;
    debugln("MAIN PYRO DISARMED (PWM=0)");
}

void armDroguePyro() {
    int duty = computeDuty(Vcc, desiredDrogueV);
    droguePWM.write(duty);
    drogueStartTime = millis();
    drogueActive = true;
    droguePyroArmTime = millis();
    droguePyroArmed = true;
    DROGUE_DEPLOY_FLAG = 1;
    debugln(String("DROGUE PYRO ARMED (V=") + String(desiredDrogueV) +
            String("V, PWM=") + String(duty) + String("/255, Duration=") +
            String(droguePWMDuration) + String("ms)"));
}

void disarmDroguePyro() {
    droguePWM.write(0);
    drogueActive = false;
    droguePyroArmed = false;
    DROGUE_DEPLOY_FLAG = 0;
    debugln("DROGUE PYRO DISARMED (PWM=0)");
}

void checkAutoDisarm() {
    if (mainPyroArmed && (millis() - mainPyroArmTime >= PYRO_ARM_DURATION)) {
        disarmMainPyro();
        debugln("MAIN PYRO auto-disarmed after timer");
    }
    if (droguePyroArmed && (millis() - droguePyroArmTime >= PYRO_ARM_DURATION)) {
        disarmDroguePyro();
        debugln("DROGUE PYRO auto-disarmed after timer");
    }
    if (mainActive && (millis() - mainStartTime >= mainPWMDuration)) {
        mainPWM.write(0);
        mainActive = false;
        debug("MAIN PYRO auto-shutdown after ");
        debug(mainPWMDuration);
        debugln("ms (PWM=0)");
    }
    if (drogueActive && (millis() - drogueStartTime >= droguePWMDuration)) {
        droguePWM.write(0);
        drogueActive = false;
        debug("DROGUE PYRO auto-shutdown after ");
        debug(droguePWMDuration);
        debugln("ms (PWM=0)");
    }
}
