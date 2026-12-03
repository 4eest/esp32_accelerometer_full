#include "data.h"
#include "serverinterface.h"
#include <Arduino.h>
#include <WiFi.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>

// WiFi credentials and constants

const char *ssid = "team29-ESP32-Access-Point";
const char *password = "team29isawesome";
const int LED_PIN = 2;

// Global variables for manipulation in the loops.

struct sensorData data = {0.0, 0.0, 0.0, 0.0, 0.0, 0.0}; // Initialize sensorData with default values

struct sensorData sensorBuffer[10] = {{0.0, 0.0, 0.0, 0.0, 0.0, 0.0}}; // Buffer to hold the last 10 sensor readings
int bufferIndex = 0; // Index to keep track of the current position in the buffer

float accMagnitude = 0.0; // Magnitude of acceleration
float gyroMagnitude = 0.0; // Magnitude of gyroscope data

struct uController uC = {false, false, false}; // Initialize uController with default values

struct usrCommands uCmd; // globals are zero-initialized, so all flags start false

// WebSocket server instance
AsyncWebServer server(80);
AsyncWebSocket ws("/ws");           // WebSocket lives at ws://<ip>/ws

unsigned long lastSend = 0;   // Timestamp for the last data send operation
unsigned long lastSample = 0; // Timestamp for the last sensor read

const unsigned long SAMPLE_INTERVAL_MS = 10; // 100 Hz sensor reads
const unsigned long SEND_INTERVAL_MS = 50;   // 20 Hz stream to the browser

bool debugMode = false; // Flag to indicate if debug mode is enabled