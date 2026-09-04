/*
 * ============================================================
 * EEEE1002 - Week 7 Sign-Off 2
 * EEEBot EXPANSION CODE (Expansion / Logic Board ESP32)
 *
 * Line following: 6 sensors with weighted average PID
 * Colour detection + tasks: Ultra-strict ratio detection
 *
 * Sends motor/servo commands to the Mainboard ESP32 via I2C
 * using the official firmware protocol (6 bytes, 3x int16_t).
 *
 * Pin Assignments (Expansion ESP32):
 * Line Sensors (6): 15, 2, 4, 14, 27, 26
 * TCS3200 S0 / S1 : 23 / 19  (Frequency Scaling)
 * TCS3200 S2 / S3 : 25 / 16  (Colour Filter Select)
 * TCS3200 OUT     : 13       (Pulse Output Signal)
 * NeoPixel LED    : 32
 * Buzzer          : 33
 * I2C SDA / SCL   : 21 / 22  (to Mainboard ESP32)
 * ============================================================
 */

// ── Libraries ─────────────────────────────────────────────────
#include <Wire.h>
#include <Adafruit_NeoPixel.h>

// ── I2C ──────────────────────────────────────────────────────
#define I2C_SLAVE_ADDR  0x04

// ── Note Definitions ──────────────────────────────────────────
#define NOTE_A4  440
#define NOTE_AS4 466
#define NOTE_B4  494
#define NOTE_C5  523
#define NOTE_CS5 554
#define NOTE_D5  587
#define NOTE_DS5 622
#define NOTE_E5  659
#define NOTE_F5  698
#define NOTE_FS5 740
#define NOTE_G5  784
#define NOTE_GS5 831
#define NOTE_A5  880
#define NOTE_F4  349
#define NOTE_GS4 415

// ── Line Sensor Pin Definitions ──────────────────────────────
#define NUM_SENSORS 6
const int sensorPins[NUM_SENSORS] = {15, 2, 4, 14, 27, 26};

// ── TCS3200 Colour Sensor ────────────────────────────────────
#define TCS_S0   23
#define TCS_S1   19
#define TCS_S2   25
#define TCS_S3   16
#define TCS_OUT  13

// ── NeoPixel LED Strip ───────────────────────────────────────
#define NEO_PIN    32
#define NEO_COUNT  8
Adafruit_NeoPixel strip(NEO_COUNT, NEO_PIN, NEO_GRB + NEO_KHZ800);

// ── Buzzer ───────────────────────────────────────────────────
#define BUZZER_PIN 33

// ═══════════════════════════════════════════════════════════════
//  LINE FOLLOWING
// ═══════════════════════════════════════════════════════════════

// Calibration arrays (sized for 6 sensors)
int sensorMin[NUM_SENSORS] = {4095, 4095, 4095, 4095, 4095, 4095};
int sensorMax[NUM_SENSORS] = {0, 0, 0, 0, 0, 0};
int sensorCalibrated[NUM_SENSORS];

// Sensor weights for 6 sensors
int weights[NUM_SENSORS] = {-50, -30, -10, 10, 30, 50};

// PID variables
float Kp = 1.0;
float Ki = 0.01;
float Kd = 0.5;

float error = 0;
float lastError = 0;
float integral = 0;
float derivative = 0;
float pidOutput = 0;

// Motor values
int baseSpeed = 130;
int leftMotor = 0;
int rightMotor = 0;
int steeringAngle = 90;

// Scaling factor for motor speed adjustment
float K_motor = 0.3;

// Timing
#define WAIT      2000
#define WAIT_LOW  500

// ── Colour Sensor Variables ───────────────────────────────────
long redPulse   = 0;
long greenPulse = 0;
long bluePulse  = 0;
long clearPulse = 0;

// ── Colour Detection Tuning Knobs (ULTRA STRICT) ──────────────
#define RATIO_THRESH      0.93    // Back to maximum strictness
#define YELLOW_CLOSENESS  0.40
#define CONFIRM_READS     3       // Confirmations needed
#define MIN_CLEAR_PULSE   3
#define MAX_CLEAR_PULSE   45000
#define MAX_RGB_PULSE     300

// ── Blue Task – Star Wars Imperial March ─────────────────────
int melody[] = {
  NOTE_A4, NOTE_A4, NOTE_A4, NOTE_F4, NOTE_C5,
  NOTE_A4, NOTE_F4, NOTE_C5, NOTE_A4, 0,
  NOTE_E5, NOTE_E5, NOTE_E5, NOTE_F5, NOTE_C5,
  NOTE_GS4, NOTE_F4, NOTE_C5, NOTE_A4, 0
};
int noteDurations[] = {
  4, 4, 4, 6, 16,
  4, 6, 16, 2, 4,
  4, 4, 4, 6, 16,
  4, 6, 16, 2, 4
};
const int MELODY_LEN = sizeof(melody) / sizeof(melody[0]);

// ═══════════════════════════════════════════════════════════════
//  SETUP
// ═══════════════════════════════════════════════════════════════
void setup() {
  Serial.begin(115200);
  Serial.println("EEEBot Week 7 Expansion – Initialising...");

  // I2C Master
  Wire.begin();

  // Line sensor pins
  for (int i = 0; i < NUM_SENSORS; i++) {
    pinMode(sensorPins[i], INPUT);
  }

  // TCS3200 Colour Sensor
  pinMode(TCS_S0, OUTPUT);
  pinMode(TCS_S1, OUTPUT);
  pinMode(TCS_S2, OUTPUT);
  pinMode(TCS_S3, OUTPUT);
  pinMode(TCS_OUT, INPUT);
  
  // 100% frequency scaling
  digitalWrite(TCS_S0, HIGH);
  digitalWrite(TCS_S1, HIGH);

  // NeoPixel Strip
  strip.begin();
  strip.setBrightness(60);
  strip.clear();
  strip.show();

  // Buzzer
  pinMode(BUZZER_PIN, OUTPUT);

  // Reset motors and servo on startup
  writeMotorAndSteering();
  delay(WAIT);

  // Run line sensor calibration
  calibrateSensors();
  delay(WAIT);

  Serial.println("Starting line following + colour detection...");
}

// ═══════════════════════════════════════════════════════════════
//  MAIN LOOP
// ═══════════════════════════════════════════════════════════════
void loop() {
  // ── Check colour sensor ──
  readColourSensor();
  String colour = detectColour();

  if (colour == "RED") {
    Serial.println(">> RED detected: NeoPixel light sequence");
    stopMotors();
    setStripColour(255, 0, 0);
    taskRed();
    clearStrip();
    blinkOffColour();

  } else if (colour == "BLUE") {
    Serial.println(">> BLUE detected: Buzzer audio sequence");
    stopMotors();
    setStripColour(0, 0, 255);
    taskBlue();
    clearStrip();
    blinkOffColour();

  } else if (colour == "GREEN") {
    Serial.println(">> GREEN detected: Emergency stop 3 s");
    setStripColour(0, 255, 0);
    taskGreen();
    clearStrip();
    blinkOffColour();

  } else if (colour == "YELLOW") {
    Serial.println(">> YELLOW detected: 180-degree turn");
    stopMotors();
    setStripColour(255, 255, 0);
    taskYellow();
    clearStrip();

  } else {
    // ── Default: PID line following ──
    readSensors();
    calculatePID();
    applyPIDControl();
  }
}

// ═══════════════════════════════════════════════════════════════
//  I2C MOTOR COMMAND
// ═══════════════════════════════════════════════════════════════
void writeMotorAndSteering() {
  Wire.beginTransmission(I2C_SLAVE_ADDR);
  Wire.write((byte)((leftMotor & 0x0000FF00) >> 8));
  Wire.write((byte)(leftMotor & 0x000000FF));
  Wire.write((byte)((rightMotor & 0x0000FF00) >> 8));
  Wire.write((byte)(rightMotor & 0x000000FF));
  Wire.write((byte)((steeringAngle & 0x0000FF00) >> 8));
  Wire.write((byte)(steeringAngle & 0x000000FF));
  Wire.endTransmission();
}

void stopMotors() {
  leftMotor = 0;
  rightMotor = 0;
  steeringAngle = 90;
  writeMotorAndSteering();
}

// ═══════════════════════════════════════════════════════════════
//  LED HELPERS
// ═══════════════════════════════════════════════════════════════
void setStripColour(uint8_t r, uint8_t g, uint8_t b) {
  for (int i = 0; i < NEO_COUNT; i++) {
    strip.setPixelColor(i, strip.Color(r, g, b));
  }
  strip.show();
}

void clearStrip() {
  strip.clear();
  strip.show();
}

// ═══════════════════════════════════════════════════════════════
//  LINE SENSOR CALIBRATION
// ═══════════════════════════════════════════════════════════════
void calibrateSensors() {
  Serial.println("Starting calibration...");
  Serial.println("Place robot over BLACK line in 6 seconds...");

  for (int i = 0; i < 6; i++) {
    setStripColour(255, 0, 0);
    delay(WAIT_LOW);
    clearStrip();
    delay(WAIT_LOW);
  }

  Serial.println("Reading black values...");
  setStripColour(255, 0, 0);  
  for (int i = 0; i < 200; i++) {
    for (int j = 0; j < NUM_SENSORS; j++) {
      int v = analogRead(sensorPins[j]);
      if (v < sensorMin[j]) sensorMin[j] = v;
      if (v > sensorMax[j]) sensorMax[j] = v;
    }
    delay(10);
  }
  delay(WAIT_LOW);
  clearStrip();

  Serial.println("Place robot over WHITE surface in 6 seconds...");

  for (int i = 0; i < 6; i++) {
    setStripColour(0, 255, 0);
    delay(WAIT_LOW);
    clearStrip();
    delay(WAIT_LOW);
  }

  Serial.println("Reading white values...");
  setStripColour(0, 255, 0);  
  for (int i = 0; i < 200; i++) {
    for (int j = 0; j < NUM_SENSORS; j++) {
      int v = analogRead(sensorPins[j]);
      if (v < sensorMin[j]) sensorMin[j] = v;
      if (v > sensorMax[j]) sensorMax[j] = v;
    }
    delay(10);
  }
  delay(WAIT_LOW);
  clearStrip();

  Serial.println("Calibration complete!");
  setStripColour(0, 0, 255);
  Serial.println("BLUE LED: Place EEEBot on line – 5 s");
  delay(5000);
  clearStrip();
}

// ═══════════════════════════════════════════════════════════════
//  READ & CALIBRATE LINE SENSORS
// ═══════════════════════════════════════════════════════════════
void readSensors() {
  for (int i = 0; i < NUM_SENSORS; i++) {
    int raw = analogRead(sensorPins[i]);
    sensorCalibrated[i] = map(raw, sensorMin[i], sensorMax[i], 1000, 0);
    sensorCalibrated[i] = constrain(sensorCalibrated[i], 0, 1000);
  }
}

// ═══════════════════════════════════════════════════════════════
//  WEIGHTED AVERAGE
// ═══════════════════════════════════════════════════════════════
float calculateWeightedAverage() {
  long numerator = 0;
  long denominator = 0;

  for (int i = 0; i < NUM_SENSORS; i++) {
    numerator += (long)weights[i] * sensorCalibrated[i];
    denominator += sensorCalibrated[i];
  }

  if (denominator == 0) return 0;  
  return (float)numerator / denominator;
}

// ═══════════════════════════════════════════════════════════════
//  PID CALCULATION
// ═══════════════════════════════════════════════════════════════
void calculatePID() {
  float weightedAvg = calculateWeightedAverage();

  error = 0 - weightedAvg;  

  float P = Kp * error;

  integral += error;
  float I = Ki * integral;

  derivative = error - lastError;
  float D = Kd * derivative;

  pidOutput = P + I + D;
  lastError = error;
}

// ═══════════════════════════════════════════════════════════════
//  APPLY PID TO MOTORS
// ═══════════════════════════════════════════════════════════════
void applyPIDControl() {
  steeringAngle = 90 + (int)pidOutput;
  steeringAngle = constrain(steeringAngle, 0, 180);

  float turnFactor = 1.0 - constrain(abs(pidOutput) / 90.0, 0.0, 0.6);
  int dynamicSpeed = max((int)(baseSpeed * turnFactor), 110);

  leftMotor  = dynamicSpeed + (int)(K_motor * pidOutput);
  rightMotor = dynamicSpeed - (int)(K_motor * pidOutput);
  leftMotor  = constrain(leftMotor,  110, 255);
  rightMotor = constrain(rightMotor, 110, 255);

  writeMotorAndSteering();
}

// ═══════════════════════════════════════════════════════════════
//  COLOUR SENSOR – READ
// ═══════════════════════════════════════════════════════════════
void readColourSensor() {
  digitalWrite(TCS_S2, LOW);
  digitalWrite(TCS_S3, LOW);
  delay(10);
  redPulse = pulseIn(TCS_OUT, LOW, 50000);

  digitalWrite(TCS_S2, HIGH);
  digitalWrite(TCS_S3, HIGH);
  delay(10);
  greenPulse = pulseIn(TCS_OUT, LOW, 50000);

  digitalWrite(TCS_S2, LOW);
  digitalWrite(TCS_S3, HIGH);
  delay(10);
  bluePulse = pulseIn(TCS_OUT, LOW, 50000);

  digitalWrite(TCS_S2, HIGH);
  digitalWrite(TCS_S3, LOW);
  delay(10);
  clearPulse = pulseIn(TCS_OUT, LOW, 50000);
}

// ═══════════════════════════════════════════════════════════════
//  COLOUR DETECTION  (ratio-based with floor filter)
// ═══════════════════════════════════════════════════════════════
String lastDetected = "NONE";
int    confirmCount = 0;

String classifyColour() {
  if (clearPulse < MIN_CLEAR_PULSE || clearPulse > MAX_CLEAR_PULSE) return "NONE";
  if (redPulse == 0 || greenPulse == 0 || bluePulse == 0) return "NONE";
  if (redPulse > MAX_RGB_PULSE && greenPulse > MAX_RGB_PULSE && bluePulse > MAX_RGB_PULSE) return "NONE";
  
  if (redPulse < 50 && greenPulse < 50 && bluePulse < 50) return "NONE";

  // Prevent grey/white floor from triggering Red
  long minPulse = min(redPulse, min(greenPulse, bluePulse));
  long maxPulse = max(redPulse, max(greenPulse, bluePulse));
  if (maxPulse - minPulse < 40) return "NONE"; 

  float r = (float)redPulse;
  float g = (float)greenPulse;
  float b = (float)bluePulse;

  float rToG = r / g;   float rToB = r / b;
  float gToR = g / r;   float gToB = g / b;
  float bToR = b / r;   float bToG = b / g;

  // YELLOW
  if (rToB <= RATIO_THRESH && gToB <= RATIO_THRESH) {
    float rgDiff = (r + g > 0) ? fabs(r - g) / (r + g) : 1.0;
    if (rgDiff < YELLOW_CLOSENESS) return "YELLOW";
  }

  // Single dominant channel
  if (rToG <= RATIO_THRESH && rToB <= RATIO_THRESH) return "RED";
  if (gToR <= RATIO_THRESH && gToB <= RATIO_THRESH) return "GREEN";
  if (bToR <= RATIO_THRESH && bToG <= RATIO_THRESH) return "BLUE";

  return "NONE";
}

String detectColour() {
  String raw = classifyColour();

  if (raw == lastDetected && raw != "NONE") {
    confirmCount++;
  } else {
    lastDetected = raw;
    confirmCount = (raw != "NONE") ? 1 : 0;
  }

  if (confirmCount >= CONFIRM_READS) {
    confirmCount = 0;
    lastDetected = "NONE";
    return raw;
  }

  return "NONE";
}

// ═══════════════════════════════════════════════════════════════
//  TASK: RED – NeoPixel Light Sequence
// ═══════════════════════════════════════════════════════════════
void taskRed() {
  unsigned long start = millis();
  while (millis() - start < 10000) {
    for (int i = 0; i < NEO_COUNT; i++) {
      for (int j = 0; j < NEO_COUNT; j++) strip.setPixelColor(j, strip.Color(40, 0, 0));
      strip.setPixelColor(i, strip.Color(255, 50, 50));
      strip.show(); delay(80);
    }
  }
}

// ═══════════════════════════════════════════════════════════════
//  TASK: BLUE – Buzzer Audio Sequence
// ═══════════════════════════════════════════════════════════════
void taskBlue() {
  unsigned long start = millis();
  while (millis() - start < 10000) {
    for (int i = 0; i < MELODY_LEN; i++) {
      if (millis() - start >= 10000) break;
      int noteDurationMs = 1000 / noteDurations[i];
      if (melody[i] != 0) {
        tone(BUZZER_PIN, melody[i], noteDurationMs);
        setStripColour(0, 0, 255);
      } else {
        setStripColour(0, 0, 40);
      }
      delay((int)(noteDurationMs * 1.3));
      noTone(BUZZER_PIN);
      setStripColour(0, 0, 80); delay(10);
    }
  }
  noTone(BUZZER_PIN);
}

// ═══════════════════════════════════════════════════════════════
//  TASK: GREEN – Emergency Stop
// ═══════════════════════════════════════════════════════════════
void taskGreen() {
  stopMotors();
  unsigned long start = millis();
  while (millis() - start < 3000) {
    setStripColour(0, 255, 0); delay(300);
    setStripColour(0, 40, 0); delay(300);
  }
  error = 0; lastError = 0; integral = 0;
}

// ═══════════════════════════════════════════════════════════════
//  TASK: YELLOW – 180-Degree Turn
// ═══════════════════════════════════════════════════════════════
#define TURN_DURATION_MS  1200
void taskYellow() {
  leftMotor = -180; rightMotor = 180; steeringAngle = 0;
  writeMotorAndSteering(); delay(200);

  unsigned long start = millis();
  while (millis() - start < TURN_DURATION_MS) {
    for (int i = 0; i < NEO_COUNT && millis() - start < TURN_DURATION_MS; i++) {
      for (int j = 0; j < NEO_COUNT; j++) strip.setPixelColor(j, strip.Color(40, 40, 0));
      strip.setPixelColor(i, strip.Color(255, 255, 0));
      strip.show(); delay(60);
    }
  }
  stopMotors();
  error = 0; lastError = 0; integral = 0;
}

// ═══════════════════════════════════════════════════════════════
//  HELPER: Blink Off Colour
// ═══════════════════════════════════════════════════════════════
void blinkOffColour() {
  leftMotor = baseSpeed; rightMotor = baseSpeed; steeringAngle = 90;
  writeMotorAndSteering(); delay(250); stopMotors();
}