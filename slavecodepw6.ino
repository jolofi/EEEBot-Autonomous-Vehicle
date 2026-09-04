#include <Wire.h>
#include <ESP32Encoder.h>
#include <ESP32Servo.h>

Servo steeringServo;

// encoder objects
ESP32Encoder encoder1;
ESP32Encoder encoder2;

// 16-bit encoder counters
int16_t enc1Count = 0;
int16_t enc2Count = 0;

#define I2C_SLAVE_ADDR 0x04

// Motor driver pins
#define enA 33
#define enB 25
#define INa 26
#define INb 27
#define INc 14
#define INd 12

// PWM config
const int freq = 2000;
const int ledChannela = 11;
const int ledChannelb = 12;
const int resolution = 8;

// Servo pin
int servoPin = 13;

// Voltmeter & LED outputs
#define Vout 32
#define X 16
#define Y 17
#define Z 4

int displayNumber = -1;

void setup() {

  ESP32Encoder::useInternalWeakPullResistors = puType::up;

  encoder1.attachHalfQuad(35, 34);
  encoder2.attachHalfQuad(39, 36);

  encoder1.setCount(0);
  encoder2.setCount(0);

  ledcAttachChannel(enA, freq, resolution, ledChannela);
  ledcAttachChannel(enB, freq, resolution, ledChannelb);

  ESP32PWM::allocateTimer(0);
  ESP32PWM::allocateTimer(1);
  ESP32PWM::allocateTimer(2);
  ESP32PWM::allocateTimer(3);

  steeringServo.setPeriodHertz(50);
  steeringServo.attach(servoPin, 500, 2400);

  pinMode(INa, OUTPUT);
  pinMode(INb, OUTPUT);
  pinMode(INc, OUTPUT);
  pinMode(INd, OUTPUT);

  Wire.begin(I2C_SLAVE_ADDR);
  Wire.onReceive(onReceive);
  Wire.onRequest(onRequest);

  pinMode(Vout, INPUT);
  pinMode(X, OUTPUT);
  pinMode(Y, OUTPUT);
  pinMode(Z, OUTPUT);

  Serial.begin(115200);
  Serial.println("ESP32 Running");
}

void loop() {

  enc1Count = encoder1.getCount();
  enc2Count = encoder2.getCount();

  int batteryVoltageADC = analogRead(Vout);
  batteryVoltageADC = constrain(batteryVoltageADC, 0, 3723);

  if (batteryVoltageADC <= 2615)      displayNumber = 0;
  else if (batteryVoltageADC <= 2836) displayNumber = 1;
  else if (batteryVoltageADC <= 3058) displayNumber = 2;
  else if (batteryVoltageADC <= 3280) displayNumber = 3;
  else if (batteryVoltageADC <= 3501) displayNumber = 4;
  else                                displayNumber = 5;

  digitalWrite(X, (displayNumber >> 2) & 1);
  digitalWrite(Y, (displayNumber >> 1) & 1);
  digitalWrite(Z, (displayNumber >> 0) & 1);
}

void onRequest() {
  Wire.write((byte)((enc1Count & 0xFF00) >> 8));
  Wire.write((byte)(enc1Count & 0x00FF));
  Wire.write((byte)((enc2Count & 0xFF00) >> 8));
  Wire.write((byte)(enc2Count & 0x00FF));
}

void onReceive(int howMany){

  if(howMany != 6){
    while(Wire.available()) Wire.read();
    return;
  }

  int16_t leftMotor_speed;
  int16_t rightMotor_speed;
  int16_t servoAngle;

  leftMotor_speed  = (Wire.read() << 8) | Wire.read();
  rightMotor_speed = (Wire.read() << 8) | Wire.read();
  servoAngle       = (Wire.read() << 8) | Wire.read();

  setSteeringAngle(servoAngle);
  runMotors(leftMotor_speed, rightMotor_speed);
}

void setSteeringAngle(int steeringAngle){
  steeringServo.write(steeringAngle);
}

void runMotors(int leftMotor_speed, int rightMotor_speed){

  leftMotor_speed  = constrain(leftMotor_speed, -255, 255);
  rightMotor_speed = constrain(rightMotor_speed, -255, 255);

  ledcWrite(enA, abs(leftMotor_speed));
  ledcWrite(enB, abs(rightMotor_speed));

  digitalWrite(INa, leftMotor_speed  < 0 ? LOW : HIGH);
  digitalWrite(INb, leftMotor_speed  < 0 ? HIGH : LOW);
  digitalWrite(INc, rightMotor_speed < 0 ? LOW : HIGH);
  digitalWrite(INd, rightMotor_speed < 0 ? HIGH : LOW);
}
