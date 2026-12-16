#include <Wire.h>
#include <SFE_BMP180.h>
#include "mpu.h"  
#include <BasicLinearAlgebra.h>
#include "defs.h"
#include "data_types.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
using namespace BLA;

float kalmanFilter(float z);  



SFE_BMP180 bmp180;
#define MPU_ADDRESS     0x68
#define MPU_ACCEL_RANGE 16
#define GYRO_RANGE      1000

MPU6050 mpu(MPU_ADDRESS, MPU_ACCEL_RANGE, GYRO_RANGE);  
extern QueueHandle_t kalman2D_input_queue_handle;
extern QueueHandle_t debug_to_term_queue_handle; 


extern altimeter_type_t altimeter_packet; 
extern String filename;
extern SemaphoreHandle_t bmp180_mutex;
float pitch = 0;
float roll = 0;
float yaw = 0;

extern float timeStep;  // Use timeStep defined in main.cpp

const int mainPin = 26; // Pin for LED
const int droguePin =27;

float gyroX_offset = 0.0;
float gyroY_offset = 0.0;
float gyroZ_offset = 0.0;
int flightState =0;


extern float AltitudeKalman, VelocityVerticalKalman;







void calibrateSensor() {
  const int numReadings = 100;
   float x_sum = 0, y_sum = 0, z_sum = 0;
   AltitudeKalman =0; 
   VelocityVerticalKalman =0;

for (int i = 0; i < numReadings; i++) {
    x_sum += mpu.readXAngularVelocity();
    y_sum += mpu.readYAngularVelocity();
    z_sum += mpu.readZAngularVelocity();
    delay(10);
}


  gyroX_offset = x_sum / numReadings;
  gyroY_offset = y_sum / numReadings;
  gyroZ_offset = z_sum / numReadings;


}


float Po;
float AccYInertial;
float AccZInertial;
float AccYInertial_g;
float AccX_offset = 0.0;
float AngleRoll, AnglePitch;
