/* CICS256: Make
 * Arduino 101
  */

#include <Arduino.h>
#include <WiFi.h> // header we need to include for WiFi functions
#include <HTTPClient.h>

const char* ssid = "Paul Mifsud"; // access point ssid
const char* pass = "cmsc_234"; // access point password

bool increasing = true;
int led_value=0;

// Access setter site.
const char* setter = "http://192.168.4.1/set?value=";

void setup(void) {
  Serial.begin(115200);

  // Based on https://randomnerdtutorials.com/esp32-client-server-wi-fi/.
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, pass);
  Serial.println("Connecting");
  while(WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("");
  Serial.println("Connected to WiFi network!");
}

void loop() {
  // Change led value!
  if (increasing) {
    led_value++;
  } else {
    led_value--;
  }

  if (led_value >= 255) {
    increasing = false;
  } else if (led_value <= 0) {
    increasing = true;
  }

  // If we are connected...
  if (WiFi.status() == WL_CONNECTED) {
    // Set led_value.
    String setter_plus = setter;
    setter_plus += led_value;
    
    httpRequest(setter_plus);
  }
}

// HTTP request function.
// Return true if success.
bool httpRequest(const String serverName) {
  WiFiClient client;
  HTTPClient http;

  http.begin(client, serverName);

  // Send request.
  int httpResponseCode = http.GET();
  bool responded = false;

  if (httpResponseCode > 0) {
    responded = true;
  }

  http.end();
  return responded;
}