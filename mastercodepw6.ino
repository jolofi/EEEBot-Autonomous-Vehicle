#include <Wire.h>

/* ================= SENSOR PINS ================= */
#define R5 27
#define R4 26
#define R3 14
#define R2 4
#define R1 2
#define R0 15

int sensorPins[6] = {R0, R1, R2, R3, R4, R5};

/* Sensor positions in mm (centre = 0)
   Outer sensors intentionally weighted more */
float sensorPos[6] = {
  -70,   // R0 (outer left)
  -40,   // R1
  -15,   // R2
   15,   // R3
   40,   // R4
   70    // R5 (outer right)
};

/* ================= PID ================= */
float Kp = 0.6;
float Ki = 0.03;
float Kd = 0.22;

float error = 0;
float lastError = 0;
float integral = 0;

/* =============== MOTION ================= */
int centreAngle = 90;
int baseSpeed = 105;       // slightly slower for curves
float motorScale = 0.12;

/* ================= I2C ================= */
#define SLAVE_ADDR 0x04

/* ===== Line memory ===== */
float lastPosition = 0;

void setup() {
  Serial.begin(115200);
  Wire.begin();

  for (int i = 0; i < 6; i++) {
    pinMode(sensorPins[i], INPUT);
  }

  Serial.println("MASTER RUNNING");
}

/* -------- Line Position (6 sensors + memory) -------- */
float getLinePosition() {
  float weightedSum = 0;
  float sum = 0;

  for (int i = 0; i < 6; i++) {
    int raw = analogRead(sensorPins[i]);
    int darkness = 4095 - raw;

    // Lower threshold so outer sensors trigger reliably
    if (darkness < 160) continue;

    weightedSum += darkness * sensorPos[i];
    sum += darkness;
  }

  // If any meaningful detection, update memory
  if (sum > 120) {
    lastPosition = weightedSum / sum;
  }

  // Always return last known position
  return lastPosition;
}

/* -------- Send data to slave -------- */
void sendToSlave(int16_t leftSpeed, int16_t rightSpeed, int16_t servoAngle) {

  Wire.beginTransmission(SLAVE_ADDR);

  Wire.write((leftSpeed >> 8) & 0xFF);
  Wire.write(leftSpeed & 0xFF);

  Wire.write((rightSpeed >> 8) & 0xFF);
  Wire.write(rightSpeed & 0xFF);

  Wire.write((servoAngle >> 8) & 0xFF);
  Wire.write(servoAngle & 0xFF);

  Wire.endTransmission();
}

void loop() {

  float position = getLinePosition();

  // Steering error (correct sign)
  error = -position;

  // Integral for curve persistence
  integral += error;
  integral = constrain(integral, -300, 300);

  float derivative = error - lastError;

  float correction = (Kp * error) +
                     (Ki * integral) +
                     (Kd * derivative);

  correction = constrain(correction, -30, 30);
  lastError = error;

  int servoAngle = constrain(centreAngle + correction, 50, 130);

  // Slow down slightly on big turns
  int speedReduction = abs(correction) * 0.8;
  int speed = baseSpeed - speedReduction;
  speed = constrain(speed, 80, baseSpeed);

  // Negative = forward (motor polarity)
  int leftSpeed  = -(speed + motorScale * correction);
  int rightSpeed = -(speed - motorScale * correction);

  // Minimum torque
  if (abs(leftSpeed) < 95)  leftSpeed = -95;
  if (abs(rightSpeed) < 95) rightSpeed = -95;

  sendToSlave(leftSpeed, rightSpeed, servoAngle);

  delay(12);
}