#pragma once

#include "data.h"

bool readSensor(); // Function to read sensor data and update the global 'data' structure
void computeMagnitude(); // Function to compute the magnitude of acceleration and gyroscope data
void calibrateSensor();
void measureSensor();
void resetSensor();
void updateLEDState();

bool checkSensor();
bool startSensor();
void wakeSensor();
struct sensorData takeAverage(int samples, int delayMs);
