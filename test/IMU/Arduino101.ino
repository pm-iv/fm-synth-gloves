/* CICS256: Make
 * Arduino 101
  */

#include <Arduino.h>

// Necessary for MPU6050 IMU.
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <Wire.h>

// See documentation: https://registry.platformio.org/libraries/adafruit/Adafruit%20MPU6050/examples/
Adafruit_MPU6050 mpu;


void setup(void) {
  Serial.begin(115200);

  // Pause until serial console opens.
  delay(2000);
  
  Serial.println("TEST!");
  
  // Attempt initialization.
  if (!mpu.begin()) {
    Serial.println("No MPU6050 is connected.");
    while (1)
      delay(10);
  }
  Serial.println("MPU6050 connected!");

  // Set ranges for IMU.
  mpu.setAccelerometerRange(MPU6050_RANGE_8_G);
  mpu.setGyroRange(MPU6050_RANGE_500_DEG);
  mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);

  delay(100);
}


void loop(void) {
  sensors_event_t a, g, temp;
  mpu.getEvent(&a, &g, &temp);

  auto aread = a.acceleration;    // Acceleration
  auto gread = g.gyro;            // Rotation
  auto tread = temp.temperature;  // (Internal) Temperature? Not sure.
  
  String text = "";
  // Acceleration
  text += "Acceleration (m/s^2)";
  text += "\n  X: "; text += aread.x;
  text += "\n  Y: "; text += aread.y;
  text += "\n  Z: "; text += aread.z;
  // Rotation
  text += "Rotation (rad/s)";
  text += "\n  X: "; text += gread.x;
  text += "\n  Y: "; text += gread.y;
  text += "\n  Z: "; text += gread.z;
  // Temperature
  text += "Temperature (°C)";
  text += "\n  "; text += tread;

  Serial.println(text);
  delay(500);
}