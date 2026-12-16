#ifndef PYRO_CONTROL_H
#define PYRO_CONTROL_H

#include <Arduino.h>
#include <ESP32PWM.h>

struct PWMConfig {
    float vcc;
    float drogue_voltage;
    float main_voltage;
    unsigned long drogue_duration_ms;
    unsigned long main_duration_ms;
};

extern ESP32PWM droguePWM;
extern ESP32PWM mainPWM;
extern const float DEFAULT_PWM_VCC_FALLBACK;
extern float Vcc;
extern float desiredDrogueV;
extern float desiredMainV;
extern unsigned long droguePWMDuration;
extern unsigned long mainPWMDuration;
extern unsigned long mainPyroArmTime;
extern unsigned long droguePyroArmTime;
extern const unsigned long PYRO_ARM_DURATION;
extern bool mainPyroArmed;
extern bool droguePyroArmed;
extern unsigned long drogueStartTime;
extern unsigned long mainStartTime;
extern bool drogueActive;
extern bool mainActive;
extern volatile uint8_t DROGUE_DEPLOY_FLAG;
extern volatile uint8_t MAIN_CHUTE_EJECT_FLAG;
extern volatile bool g_pyro_pwm_ready;

bool parsePWMConfig(const char* jsonStr, PWMConfig& config);
void applyPWMConfig(const PWMConfig& config);
int computeDuty(float supply_voltage, float desired_voltage);
bool isDrogueOn();
bool isMainOn();
void arm_pyros();
void disarm_pyros();
void drogueChuteDeploy();
void mainChuteDeploy();
void chutesInit();
void armMainPyro();
void disarmMainPyro();
void armDroguePyro();
void disarmDroguePyro();
void checkAutoDisarm();

#endif
