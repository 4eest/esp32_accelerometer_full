#include "serverinterface.h"
#include <Arduino.h>
#include <WiFi.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include "data.h"
#include "webpage.h"  // Include the HTML content for the web page
#include "sensorinterface.h"

// WebSocket
void onWsEvent(AsyncWebSocket* server, AsyncWebSocketClient* client,
               AwsEventType type, void* arg, uint8_t* data, size_t len) {
  if (type == WS_EVT_CONNECT) {
    Serial.printf("Client %lu connected\n", client->id());
    client->text(String("led:") + (uC.ledState ? "1" : "0"));   // send current state to the newcomer
  }
  else if (type == WS_EVT_DISCONNECT) {
    Serial.printf("Client %lu disconnected\n", client->id());
  }
  else if (type == WS_EVT_DATA) {
    // RECEIVING from the browser
    AwsFrameInfo* info = (AwsFrameInfo*)arg;
    if (info->final && info->index == 0 && info->len == len && info->opcode == WS_TEXT) {
      String msg = String((char*)data, len);
      Serial.println("Got: " + msg);

      if (msg == "toggle") {
        uCmd.toggleLED = true;
        if (debugMode) {
          Serial.println("debug: toggleLED command received");
        }
      }
      else if (msg == "calibrate") {
        uCmd.calibrate = true;
        if (debugMode) {
          Serial.println("debug: calibrate command received");
        }
      }
      else if (msg == "measure") {
        uCmd.measure = true;
        if (debugMode) {
          Serial.println("debug: measure command received");
        }
      }
      else if (msg == "reset") {
        uCmd.reset = true;
        if (debugMode) {
          Serial.println("debug: reset command received");
        }
      };
      if (debugMode) {
        Serial.printf("debug: toggleLED=%d calibrate=%d measure=%d reset=%d\n",
                      (int)uCmd.toggleLED.load(), (int)uCmd.calibrate.load(),
                      (int)uCmd.measure.load(), (int)uCmd.reset.load());
      };

      // NOTE: do NOT call handleCommands() here. This callback runs on the
      // AsyncTCP task; loop() runs on another task. Calling it from both
      // let a single toggle get applied twice (net: no change).
    }
  }
};

void sendLEDState() {
  ws.textAll(String("led:") + (uC.ledState ? "1" : "0"));  // tell ALL open pages
};

// One frame per update instead of six: "imu:ax,ay,az,gx,gy,gz"
// The socket's send queue is small; many tiny frames overflow it and frames
// (including LED updates) get silently dropped.
void sendSensorData() {
  if (ws.count() == 0) return;                 // nobody listening
  if (!ws.availableForWriteAll()) return;      // a client is backed up; skip this frame
  char buf[96];
  snprintf(buf, sizeof(buf), "imu:%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f",
           data.ax, data.ay, data.az, data.gx, data.gy, data.gz, accMagnitude, gyroMagnitude);
  ws.textAll(buf);
};

// "mdata:ax,ay,az,gx,gy,gz"
// TODO: send your actual measurement result once measureSensor() stores one.
void sendMeasurementData() {
  char buf[96];
  snprintf(buf, sizeof(buf), "mdata:%.3f,%.3f,%.3f,%.3f,%.3f,%.3f",
           data.ax, data.ay, data.az, data.gx, data.gy, data.gz);
  ws.textAll(buf);
};