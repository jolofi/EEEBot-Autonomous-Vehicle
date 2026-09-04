/*
 * EEEE1002 Project Week 4: Maze Navigation (Master ESP32)
 * Function: Reads Ultrasonic sensor and sends I2C commands to Slave Motor driver.
 * Strategy: Default-Left (Priority: Left -> Forward -> Right)
 */

#include <Wire.h> // Include Library for I2C Communication

// Define Slave I2C Address (Must match the Slave code)
#define SLAVE_ADDR 9

// Ultrasonic Sensor Pins
const int trigPin = 5;
const int echoPin = 18;

// Threshold for obstacle detection (in cm)
const int obstacleDist = 10;

void setup() {
  Wire.begin(); // Join I2C bus as Master
  Serial.begin(9600); // Start Serial for debugging
  
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);
}

void loop() {
  int distance = getDistance(); // Call function to get filtered distance
  
  // Logic: Check Front first
  if (distance > obstacleDist) {
    // Path is clear ahead
    transmitCommand('F'); // Command: Move Forward
  } 
  else {
    // Obstacle detected! Stop and evaluate.
    transmitCommand('S'); // Command: Stop
    delay(500); // Brief pause to stabilise
    
    // Check LEFT Path (Default Left Rule)
    // 1. Rotate Left
    transmitCommand('L'); 
    delay(600); // Time required to rotate 90 degrees
    transmitCommand('S'); 
    delay(200);
    
    // 2. Read Sensor again
    int leftDist = getDistance();
    
    if (leftDist > obstacleDist) {
      // Left is clear, stay here and next loop will drive Forward
      // No action needed, robot is already facing the new direction
    } 
    else {
      // Left is blocked. Check RIGHT.
      // We are currently facing Left, so turn 180 to face Right.
      transmitCommand('R'); // Rotate Right (approx 90 deg from center)
      delay(1200); // Double delay for 180 turn
      transmitCommand('S');
      delay(200);
      
      int rightDist = getDistance();
      
      if (rightDist > obstacleDist) {
        // Right is clear. Robot is facing Right. Next loop drives Forward.
      } else {
         // Dead End (Front, Left, and Right are blocked)
         // Rotate 180 to go back the way we came (relative to current Right face)
         transmitCommand('R');
         delay(600); // Another 90 deg turn
      }
    }
  }
  
  delay(100); // Short delay to prevent flooding I2C bus
}

// Function to send character command to Slave
void transmitCommand(char cmd) {
  Wire.beginTransmission(SLAVE_ADDR);
  Wire.write(cmd);
  Wire.endTransmission();
}

// Function to read Ultrasonic Sensor with Moving Average Filter
int getDistance() {
  long duration;
  int distance;
  int total = 0;
  
  // Take 3 readings and average them to remove noise
  for (int i = 0; i < 3; i++) {
    digitalWrite(trigPin, LOW);
    delayMicroseconds(2);
    digitalWrite(trigPin, HIGH);
    delayMicroseconds(10);
    digitalWrite(trigPin, LOW);
    
    duration = pulseIn(echoPin, HIGH);
    distance = duration * 0.034 / 2;
    total += distance;
    delay(10);
  }
  
  return total / 3;
}

}
