#include "sensorinterface.h"

#include <arduino.h>
#include "data.h"
#include <Wire.h>

//measuered calibration of sensor
//will take the calibration data over 10 samples
static sensorData offsets = {0.0, 0.0, 0.0, 0.0, 0.0, 0.0};

// returns false if the sensor didnt send all 14 bytes
bool readSensor() {
  // read 14 bytes starting at 0x3B: accel (6), temp (2), gyro (6)
  Wire.beginTransmission(0x68);
  Wire.write(0x3B);
  Wire.endTransmission(false);
  if (Wire.requestFrom(0x68, 14) != 14) {
    return false;
  }

  // accel
  uint8_t xFirst  = Wire.read();
  uint8_t xSecond = Wire.read();
  int16_t xWhole  = (xFirst << 8) | xSecond;

  uint8_t yFirst  = Wire.read();
  uint8_t ySecond = Wire.read();
  int16_t yWhole  = (yFirst << 8) | ySecond;

  uint8_t zFirst  = Wire.read();
  uint8_t zSecond = Wire.read();
  int16_t zWhole  = (zFirst << 8) | zSecond;

  // temperature, skip it
  Wire.read();
  Wire.read();

  //  gyro
  uint8_t gxFirst  = Wire.read();
  uint8_t gxSecond = Wire.read();
  int16_t gxWhole  = (gxFirst << 8) | gxSecond;

  uint8_t gyFirst  = Wire.read();
  uint8_t gySecond = Wire.read();
  int16_t gyWhole  = (gyFirst << 8) | gySecond;

  uint8_t gzFirst  = Wire.read();
  uint8_t gzSecond = Wire.read();
  int16_t gzWhole  = (gzFirst << 8) | gzSecond;

  //convert, then subtract the calibration
  data.ax = xWhole / 4096.0 - offsets.ax;   // 16384 counts per g at +/-2g
  data.ay = yWhole / 4096.0 - offsets.ay;
  data.az = zWhole / 4096.0 - offsets.az;

  data.gx = gxWhole / 131.0 - offsets.gx;    // 131 counts per deg/s at +/-250 deg/s
  data.gy = gyWhole / 131.0 - offsets.gy;
  data.gz = gzWhole / 131.0 - offsets.gz;
  
  computeMagnitude(); // Update the magnitude values after reading sensor data
  return true;
}

void computeMagnitude() {
    // Implement magnitude computation logic here
    // This function can calculate the magnitude of acceleration and gyroscope data
    accMagnitude = sqrt(data.ax * data.ax + data.ay * data.ay + data.az * data.az);
    gyroMagnitude = sqrt(data.gx * data.gx + data.gy * data.gy + data.gz * data.gz);
}

// zeros every axis at the current position
void calibrateSensor() {
  // clear old offsets so the average is raw data
  offsets = {0.0, 0.0, 0.0, 0.0, 0.0, 0.0};
  offsets = takeAverage(100, 10);
  Serial.println("calibrated");
}

//todo
void measureSensor() {
  // fill the buffer with 10 samples, each of their own average of 10 readings
  for (int i = 0; i < 10; i++) {
    sensorBuffer[i] = takeAverage(10, 10);
    delay(50); // give the sensor time to settle between samples
  }
};

void resetSensor() {
    // set all values to zero, including calibration
    data = {0.0, 0.0, 0.0, 0.0, 0.0, 0.0};
    offsets = {0.0, 0.0, 0.0, 0.0, 0.0, 0.0};
    accMagnitude = 0.0;
    gyroMagnitude = 0.0;
    for (int i = 0; i < 10; i++) {
        sensorBuffer[i] = {0.0, 0.0, 0.0, 0.0, 0.0, 0.0};
    }
    bufferIndex = 0;
    uC.calibrated = false;
    uC.measured = false;
    uC.ledState = false;
    digitalWrite(LED_PIN, LOW);  // turn the physical LED off to match
    uC.calibrationData = {0.0, 0.0, 0.0, 0.0, 0.0, 0.0};
};

void updateLEDState() {
  uC.ledState = !uC.ledState;          // flip first...
  digitalWrite(LED_PIN, uC.ledState);  // ...then write the NEW state
};

// checks the sensor is there, returns true if found
bool checkSensor() {
  // call chip and ask for the ID register
  Wire.beginTransmission(0x68);
  Wire.write(0x75);
  Wire.endTransmission(false);

  // get the byte back
  Wire.requestFrom(0x68, 1);
  uint8_t check = Wire.read();

  if (check == 0xFF || check == 0x00) {
    // 0xFF or 0x00 means nobody answered
    Serial.println("sensor not found, check wiring");
    return false;
  } else {
    // real answer, print it (should be 68)
    Serial.print("check: 0x");
    Serial.println(check, HEX);
    return true;
  }
}

// returns true if the sensor works
bool startSensor() {
  Wire.begin(21, 22);
  if (checkSensor()) {
    wakeSensor();
    return true;
  }
  return false;
}

// wakes the chip up (it starts asleep)
void wakeSensor() {
  // write 0x00 to register 0x6B
  Wire.beginTransmission(0x68);
  Wire.write(0x6B);
  Wire.write(0x00);
  Wire.endTransmission();

  Wire.beginTransmission(0x68);
  Wire.write(0x1c);
  Wire.write(0x10);
  Wire.endTransmission();
  delay(100); // give it time to settle before reading
}

// average over a number of samples, board has to be still
struct sensorData takeAverage(int samples, int delayMs) {
  struct sensorData sum = {0.0, 0.0, 0.0, 0.0, 0.0, 0.0};
  int good = 0;

  for (int i = 0; i < samples; i++) {
    if (readSensor()) {
      sum.ax += data.ax;
      sum.ay += data.ay;
      sum.az += data.az;
      sum.gx += data.gx;
      sum.gy += data.gy;
      sum.gz += data.gz;
      good++;
    }
    delay(delayMs);
  }

  if (good > 0) {
    sum.ax /= good;
    sum.ay /= good;
    sum.az /= good;
    sum.gx /= good;
    sum.gy /= good;
    sum.gz /= good;
  }
  return sum;
}