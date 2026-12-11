/* CICS256: Make
 * Arduino 101
  */

// Based on https://randomnerdtutorials.com/get-change-esp32-esp8266-mac-address-arduino/#set-esp32-mac-address,
//          https://randomnerdtutorials.com/esp-now-many-to-one-esp32/

#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h> // Our method of wireless communication.
#include <Wire.h>

#define BOARD_ID 1 // Should be different for each minor board.
#define MPU_ADDR 0x68

#define K 7 // Queue size.

// MACAddress for the receiver board (makerboard).
uint8_t receiverAddress[] = {0x02, 0x00, 0x00, 0x00, 0x00, 0x01};

// Data structure to send to the receiver.
typedef struct struct_message {
  int id; // Unique id for each sender board.

  // Struct for 3-axis measurements.
  struct {
    float x;
    float y;
    float z;
  } accel, gyro;
  
  float temperature;

} struct_message;

// Struct for 3-axis measurements.
struct {
  float x;
  float y;
  float z;
} accel, gyro;

// Struct for running average.
struct {
  struct {
    float queue[K];
    int qindex = 0;

    // Running average function.
    float get_avg() {
      float total = 0.0;

      // Add to total.
      for (int i = 0; i < K; i++)
        total += queue[i];
      
      return (total/K);
    }
  } x, y, z;
} avg_a, avg_g;

struct_message message;
esp_now_peer_info_t peerInfo;

// Write to a sensor register
void writeRegister(byte reg, byte value) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(reg);
  Wire.write(value);
  Wire.endTransmission();
}

// Read multiple consecutive registers
bool readRegisters(byte reg, byte count, byte *data) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(reg);

  if (Wire.endTransmission(false) != 0)
    return false;

  if (Wire.requestFrom((uint8_t)MPU_ADDR, count) != count)
    return false;

  for (byte i = 0; i < count; i++)
    data[i] = Wire.read();

  return true;
}

void setup(void) {
  Serial.begin(115200);

  // Wifi.
  WiFi.mode(WIFI_STA);

  // Initialize ESP-NOW.
  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW failed to initialize.");
    return;
  }

  // Register peer.
  memcpy(peerInfo.peer_addr, receiverAddress, 6);
  peerInfo.channel = 0;
  peerInfo.encrypt = false;

  // Add peer.
  if (esp_now_add_peer(&peerInfo) != ESP_OK) {
    Serial.println("Failed to add peer");
    return;
  }

  // IMU initialization.
  delay(1000);

  Serial.println("\nMPU6050 Raw I2C Test");

  Wire.begin(21, 22);
  Wire.setTimeOut(100);

  // Wake up sensor
  writeRegister(0x6B, 0x00);
  delay(100);

  // Accelerometer: +/- 8g
  writeRegister(0x1C, 0x10);

  // Gyroscope: +/- 500 degrees/sec
  writeRegister(0x1B, 0x08);

  Serial.println("Sensor initialization attempted.");
}

void loop(void) {
  message.id = BOARD_ID;

  byte data[14];

  // Read accelerometer, temperature and gyroscope
  if (!readRegisters(0x3B, 14, data)) {
    Serial.println("I2C read failed!");
    delay(500);
    return;
  }

  // Convert raw bytes to signed 16-bit values
  int16_t ax = (int16_t)((data[0] << 8) | data[1]);
  int16_t ay = (int16_t)((data[2] << 8) | data[3]);
  int16_t az = (int16_t)((data[4] << 8) | data[5]);

  int16_t rawTemp = (int16_t)((data[6] << 8) | data[7]);

  int16_t gx = (int16_t)((data[8] << 8) | data[9]);
  int16_t gy = (int16_t)((data[10] << 8) | data[11]);
  int16_t gz = (int16_t)((data[12] << 8) | data[13]);

  // Convert to physical units.
  accel.x = ax / 4096.0; accel.y = ay / 4096.0; accel.z = az / 4096.0;
  gyro.x = gx / 65.5; gyro.y = gy / 65.5; gyro.z = gz / 65.5;
  message.temperature = (rawTemp / 333.87) + 21.0;

  // Running average.
  avg_a.x.queue[avg_a.x.qindex] = accel.x; avg_a.y.queue[avg_a.y.qindex] = accel.y; avg_a.z.queue[avg_a.z.qindex] = accel.z;
  avg_a.x.qindex = (avg_a.x.qindex+1) % K; avg_a.y.qindex = (avg_a.y.qindex+1) % K; avg_a.z.qindex = (avg_a.z.qindex+1) % K;
  avg_g.x.queue[avg_g.x.qindex] = gyro.x;  avg_g.y.queue[avg_g.y.qindex] = gyro.y;  avg_g.z.queue[avg_g.z.qindex] = gyro.z;
  avg_g.x.qindex = (avg_g.x.qindex+1) % K; avg_g.y.qindex = (avg_g.y.qindex+1) % K; avg_g.z.qindex = (avg_g.z.qindex+1) % K;

  // Add data to message.
  message.accel.x = avg_a.x.get_avg();
  message.accel.y = avg_a.y.get_avg();
  message.accel.z = avg_a.z.get_avg();
  message.gyro.x  = avg_g.x.get_avg();
  message.gyro.y  = avg_g.y.get_avg();
  message.gyro.z  = avg_g.z.get_avg();

  // Send message.
  esp_err_t result = esp_now_send(receiverAddress, (uint8_t*) &message, sizeof(message));

  if (result == ESP_OK) {
    Serial.println("SEND SUCCESS");
  }
  else {
    Serial.println("SEND ERROR");
  }
}