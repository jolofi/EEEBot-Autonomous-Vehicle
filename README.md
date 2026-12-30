# EEEBot line-following robot

First-year electronics project at the University of Nottingham. A small car with two ESP32 boards that follows a line using six infrared sensors and PID control. Written in C++ with the Arduino framework.

## How it works

- **Main controller** (`mastercodepw6.ino`): reads the six sensors, works out the line position in millimetres as a weighted average, and runs the PID loop. If the line is lost, it steers from the last known position.
- **Motor controller** (`slavecodepw6.ino`): receives a 6-byte I2C packet (left speed, right speed, servo angle) and drives the motors and steering servo. It ignores any packet that is not 6 bytes long.
- **Battery gauge** (`slavecodepw6.ino`): reads the battery voltage with the ADC, sorts it into six levels and sends a 3-bit code to a seven-segment display through 74-series logic.

## PID settings

| Gain | Value |
|---|---|
| Kp | 0.6 |
| Ki | 0.03 |
| Kd | 0.22 |

The integral term is limited to +/-300 and the steering correction to +/-30 degrees.

## Files

The two files above are the line-following build. The other sketches are earlier exercises and sign-off tasks from the same module.

## Running it

Open each file in the Arduino IDE with ESP32 board support. Install the `ESP32Encoder` and `ESP32Servo` libraries. Flash one file to each board and join the boards' SDA, SCL and ground.
