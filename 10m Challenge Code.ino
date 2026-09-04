//********************************************************//
//* University of Nottingham                            *//
//* Department of Electrical and Electronic Engineering *//
//* UoN EEEBot                                          *//
//* *//
//* Motor & Servo Basic Test Code - Modified for 10m Challenge *//
//********************************************************//

// ASSUMPTION: Channel A is LEFT, Channel B is RIGHT

#include <ESP32Servo.h>

Servo steeringServo;

// Assuming these pin assignments are correct for your PCB. Check against the schematic.
#define enA 33  // enableA (Left Motor Speed)
#define enB 25  // enableB (Right Motor Speed)

#define INa 26  // channel A (Left) direction 1
#define INb 27  // channel A (Left) direction 2
#define INc 14  // channel B (Right) direction 1
#define INd 12  // channel B (Right) direction 2

// setting PWM properties
const int freq = 2000;
const int ledChannela = 1;
const int ledChannelb = 2;
const int resolution = 8;

int steeringAngle = 90;
int servoPin = 13; // The servo is attached to IO_13 on the ESP32 [cite: 539]


void setup() {
  // Configure the LED PWM functionalitites and attach the GPIO to be controlled
  ledcAttachChannel(enA, freq, resolution, ledChannela);
  ledcAttachChannel(enB, freq, resolution, ledChannelb);

  // allow allocation of all timers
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

  // initialise serial communication
  Serial.begin(9600);
  Serial.println("EEEBot Ready for 10m Challenge");
  
  // Center the steering at the start
  steeringServo.write(90);
}


void loop() {
  // set the speed of the motors - max speed is 255
  int leftSpeed = 255;
  int rightSpeed = 255;
  
  // Ensure steering is straight
  steeringServo.write(90);

  // 1. Move the EEEBot FORWARDS
  goForwards();
  motors(leftSpeed, rightSpeed);

  /*
   * ** ⚠️ CRITICAL: CALIBRATE THIS DELAY ⚠️ **
   * Replace 5000 with the exact milliseconds needed for your EEEBot to travel 10 meters.
   * This is the least accurate method, as advised in the guide.
   */
  delay(5000); // <-- Placeholder: Adjust this value after testing!

  // 2. Stop the EEEBot at the 10m mark
  stopMotors();
  
  // Stop indefinitely after the attempt
  while(true);
}

void moveSteering() {
  // Remove this function from the loop() for the 10m challenge. 
  // We only want to drive straight once.
}

void motors(int leftSpeed, int rightSpeed) {
  // set individual motor speed, direction is set separately

  // constrain the values to within the allowable range
  leftSpeed = constrain(leftSpeed, 0, 255);
  rightSpeed = constrain(rightSpeed, 0, 255);
  
  ledcWrite(enA, leftSpeed);
  ledcWrite(enB, rightSpeed);
  delay(25);
}

void goForwards() {
  // Assuming LOW/HIGH on INa/INb is FORWARD motion for the Left Motor
  digitalWrite(INa, LOW);
  digitalWrite(INb, HIGH);
  // Assuming LOW/HIGH on INc/INd is FORWARD motion for the Right Motor
  digitalWrite(INc, LOW);
  digitalWrite(INd, HIGH);
}

void goBackwards() {
  // Corrected for missing semicolons (and assuming INa/INb/INc/INd control direction pairs)
  // Reverses the polarity of goForwards
  digitalWrite(INa, HIGH);
  digitalWrite(INb, LOW);
  digitalWrite(INc, HIGH);
  digitalWrite(INd, LOW);
}

void goClockwise() {
  // Corrected logic: One wheel forwards, one wheel backwards to rotate on the spot.
  // Left Motor (A) Forwards, Right Motor (B) Backwards
  digitalWrite(INa, LOW);  // Left Motor Forwards
  digitalWrite(INb, HIGH);
  digitalWrite(INc, HIGH); // Right Motor Backwards
  digitalWrite(INd, LOW);
}

void goAntiClockwise() {
  // Corrected logic: One wheel backwards, one wheel forwards to rotate on the spot.
  // Left Motor (A) Backwards, Right Motor (B) Forwards
  digitalWrite(INa, HIGH); // Left Motor Backwards
  digitalWrite(INb, LOW);
  digitalWrite(INc, LOW);  // Right Motor Forwards
  digitalWrite(INd, HIGH);
}

void stopMotors() {
  // All direction pins LOW results in no current flow, providing dynamic braking[cite: 464, 554].
  digitalWrite(INa, LOW);
  digitalWrite(INb, LOW);
  digitalWrite(INc, LOW);
  digitalWrite(INd, LOW);
}
