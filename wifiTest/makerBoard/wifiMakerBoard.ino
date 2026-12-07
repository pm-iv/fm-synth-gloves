/* CICS256: Make
 * Arduino 101
  */

#include <Arduino.h>
#include <WiFi.h> // header we need to include for WiFi functions
#include <WebServer.h>

const char* ssid = "Paul Mifsud"; // !!! CHANGE THIS to your name or sth. unique
const char* pass = "cmsc_234"; // !!! NEEDS TO BE AT LEAST 8 CHARACTER LONG

WebServer server(80); // define server object, at port 80

void on_home() {
  server.send(200, "text/html", "<h1>Hi, I am \"Paul Mifsud\"<br>I am doing a project on \"FM Synth Gloves\"</h1>");
}

// replace the code AFTER the on_home function (Slide 8) with the following:
int led_value=0;

void on_get() {
  String html="{\"time\":";
  html+=millis()/1000;
  html+=",\"led_value\":";
  html+=led_value;
  html+="}";
  server.send(200, "text/html", html);
}

#define PWM_CHANNEL 0
#define LED 2

void on_set() {
  if(server.hasArg("value")) {
  led_value = server.arg("value").toInt();
  ledcWrite(PWM_CHANNEL, led_value);
  server.send(200, "text/html", "{\"result\":1}");
  } else { server.send(200, "text/html", "{\"result\":0}"); }
}

void setup(void) {
  pinMode(LED, OUTPUT);
  ledcSetup(PWM_CHANNEL, 2000, 8);
  ledcAttachPin(LED, PWM_CHANNEL);
  WiFi.mode(WIFI_AP); // set ESP in AP mode
  WiFi.softAP(ssid, pass); // sets ssid and password
  server.on("/", on_home); // home callback function
  server.on("/get", on_get); // get callback function
  server.on("/set", on_set); // set callback function
  server.begin();
}

void loop(void){
  server.handleClient(); // handle client requests, must call frequently
}