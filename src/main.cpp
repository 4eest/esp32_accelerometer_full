#include <Arduino.h>
#include <Wire.h>

// WiFi Libraries for access point
#include <WiFi.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
// src files
#include "serverinterface.h"
#include "data.h"
#include "sensorinterface.h"
#include "webpage.h"  // Include the HTML content for the web page

// Called every loop() iteration. Only acts on commands; sensor reading and
// streaming are handled separately in loop().
void handleCommands() {
  // exchange(false) reads AND clears the flag in one atomic step,
  // so a command can never be handled twice or lost between read/clear.

  // accelleration
  Serial.print("accel: ");
  Serial.print(data.ax);
  Serial.print(", ");
  Serial.print(data.ay);
  Serial.print(", ");
  Serial.print(data.az);

  //degrees per second
  Serial.print("   gyro: ");
  Serial.print(data.gx);
  Serial.print(", ");
  Serial.print(data.gy);
  Serial.print(", ");
  Serial.println(data.gz);

  if (uCmd.toggleLED.exchange(false)) {
    if (debugMode) {
      Serial.println("debug: executing updateLEDState()");
    }
    updateLEDState();
    sendLEDState();         // only send when it actually changed
  }
  if (uCmd.calibrate.exchange(false)) {
    calibrateSensor();
  }
  if (uCmd.measure.exchange(false)) {
    measureSensor();
    sendMeasurementData();  // only send when a measurement was taken
  }
  if (uCmd.reset.exchange(false)) {
    resetSensor();
    sendMeasurementData();  // send the cleared buffer to the browser
    sendLEDState();         // send the cleared LED state to the browser
    sendSensorData();      // send the cleared sensor data to the browser
  }
};

void setup() {
  Serial.begin(115200);
  delay(1000);

  // keep trying until the sensor shows up
  while (!startSensor()) {
    delay(1000);
  }

  // board needs to be still for this
  calibrateSensor();

  pinMode(LED_PIN, OUTPUT);
  
  WiFi.softAP(ssid, password);
  Serial.print("AP IP: ");
  Serial.println(WiFi.softAPIP());
  ws.onEvent(onWsEvent);
  server.addHandler(&ws);
  server.on("/", HTTP_GET, [](AsyncWebServerRequest* request) {
    request->send(200, "text/html", index_html);
  });
  server.begin();
}

void loop() {
  unsigned long now = millis();

  // 1) Commands: checked every iteration, so there's no added latency
  handleCommands();

  delay(10);  // small delay to avoid overwhelming the CPU

  // 2) Sensor: read at a fixed rate, independent of commands
  if (now - lastSample >= SAMPLE_INTERVAL_MS) {
    lastSample = now;
    if (!readSensor()) {
    Serial.println("read failed");
  }
  }

  // 3) Stream: push the latest reading to the browser at a fixed rate
  if (now - lastSend >= SEND_INTERVAL_MS) {
    lastSend = now;
    sendSensorData();
  }

  ws.cleanupClients();   // frees memory from closed connections
}
