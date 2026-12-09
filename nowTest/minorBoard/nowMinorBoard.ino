/* CICS256: Make
 * Arduino 101
  */

// Based on https://randomnerdtutorials.com/get-change-esp32-esp8266-mac-address-arduino/#set-esp32-mac-address,
//          https://randomnerdtutorials.com/esp-now-many-to-one-esp32/

#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h> // Our method of wireless communication.

#define BOARD_ID 1

// MACAddress for the receiver board (makerboard).
uint8_t receiverAddress[] = {0x02, 0x00, 0x00, 0x00, 0x00, 0x01};

// Data structure to send to the receiver.
typedef struct struct_message {
  int id; // Unique id for each sender board.
  int x;
} struct_message;

struct_message data;
esp_now_peer_info_t peerInfo;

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
}

bool increasing = true;
int led_value = 0;

void loop(void) {
  data.id = BOARD_ID;

  // Change led value!
  if (increasing) {
    led_value++;
  } else led_value--;
  // And reverse!
  if (led_value >= 255) {
    increasing = false;
  } else if (led_value <= 0) increasing = true;

  data.x = led_value;

  // Send data.
  esp_err_t result = esp_now_send(receiverAddress, (uint8_t *) &data, sizeof(data));

  if (result == ESP_OK) {
    Serial.println("SEND SUCCESS");
  }
  else {
    Serial.println("SEND ERROR");
  }
}