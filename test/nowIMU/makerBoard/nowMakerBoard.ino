/* CICS256: Make
 * Arduino 101
  */

// Based on https://randomnerdtutorials.com/get-change-esp32-esp8266-mac-address-arduino/#set-esp32-mac-address,
//          https://randomnerdtutorials.com/esp-now-many-to-one-esp32/


#include <Arduino.h>
#include <WiFi.h>
#include <esp_wifi.h>
#include <esp_now.h>

// Create a new MACAddress for the receiver board (self).
uint8_t MACAddress[] = {0x02, 0x00, 0x00, 0x00, 0x00, 0x01};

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

struct_message myData;
struct_message rightHand;

void onData(const uint8_t* mac_addr, const uint8_t* incomingData, int len) {
  memcpy(&myData, incomingData, sizeof(myData));
  rightHand.id = myData.id;

  rightHand.accel.x = myData.accel.x;
  rightHand.accel.y = myData.accel.y;
  rightHand.accel.z = myData.accel.z;
  rightHand.gyro.x  = myData.gyro.x;
  rightHand.gyro.y  = myData.gyro.y;
  rightHand.gyro.z  = myData.gyro.z;

  rightHand.temperature = myData.temperature;
}

void setup(void) {
  Serial.begin(115200);
  Serial.println();

  // Wifi.
  WiFi.mode(WIFI_STA);

  // Set new MAC address.
  esp_err_t err = esp_wifi_set_mac(WIFI_IF_STA, &MACAddress[0]);
  if (err == ESP_OK) {
    Serial.println("Successfully set MAC");
  }

  // Initialize ESP-NOW.
  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW failed to initialize.");
    return;
  }

  esp_now_register_recv_cb(esp_now_recv_cb_t(onData));

  // Print new MAC address.
  Serial.print("NEW MAC ADDRESS: ");
  Serial.println(WiFi.macAddress());
}


//====================
void loop(void) {
  /**
  Serial.print("NEW MAC ADDRESS: ");
  Serial.println(WiFi.macAddress());*/

  Serial.println("-------------------------");

  Serial.println("Accelerometer (g)");
  Serial.print("X: ");    Serial.print(rightHand.accel.x, 3);
  Serial.print("  Y: ");  Serial.print(rightHand.accel.y, 3);
  Serial.print("  Z: ");  Serial.println(rightHand.accel.z, 3);

  Serial.println("Gyroscope (deg/s)");
  Serial.print("X: ");    Serial.print(rightHand.gyro.x, 3);
  Serial.print("  Y: ");  Serial.print(rightHand.gyro.y, 3);
  Serial.print("  Z: ");  Serial.println(rightHand.gyro.z, 3);

  Serial.print("Temperature: ");
  Serial.print(rightHand.temperature, 1);
  Serial.println(" °C");
}