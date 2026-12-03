#pragma once

#include <Arduino.h>
#include <WiFi.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <atomic>

// data structures for sensor data, state management, and user commands
struct sensorData {
  float ax;
  float ay;
  float az;
  float gx;
  float gy;
  float gz;
};

// Set from the AsyncTCP task (onWsEvent), consumed in loop() on a different task,
// so the flags must be atomic.
struct usrCommands {
  std::atomic<bool> toggleLED;
  std::atomic<bool> calibrate;
  std::atomic<bool> measure;
  std::atomic<bool> reset;
};

struct uController {
  bool calibrated;
  bool measured;
  bool ledState;
  struct sensorData calibrationData;
};

extern struct sensorData data; // Current sensor readings
extern struct sensorData sensorBuffer[10]; // Buffer to hold the last 10 sensor readings
extern int bufferIndex; // Index to keep track of the current position in the buffer
extern float accMagnitude; // Magnitude of acceleration
extern float gyroMagnitude; // Magnitude of gyroscope data

extern struct uController uC; // Global uController instance
extern struct usrCommands uCmd; // Global usrCommands instance

extern const char *ssid; // WiFi SSID
extern const char *password; // WiFi password
extern const int LED_PIN; // Pin number for the LED

extern AsyncWebServer server; // Web server instance
extern AsyncWebSocket ws; // WebSocket instance

extern unsigned long lastSend;   // Timestamp for the last data send operation
extern unsigned long lastSample; // Timestamp for the last sensor read

extern const unsigned long SAMPLE_INTERVAL_MS; // how often to read the sensor
extern const unsigned long SEND_INTERVAL_MS;   // how often to stream to the browser

extern bool debugMode; // Flag to indicate if debug mode is enabled

