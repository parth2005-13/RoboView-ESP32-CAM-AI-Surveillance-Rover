// motor_control.h

#ifndef MOTOR_CONTROL_H
#define MOTOR_CONTROL_H

#include <Arduino.h>

// Initialize motors
void initMotors();

// Direction commands
void moveForward();
void moveBackward();
void turnLeft();
void turnRight();
void stopMotors();

// Speed control
void setMotorSpeed(int speed);
int  getMotorSpeed();

// Watchdog
void feedMotorWatchdog();
void checkMotorWatchdog();

// Angle rotation
void rotateByAngle(int degrees);

// Calibration
void setRotationCalibration(int ms);
int  getRotationCalibration();

// I2C pause/resume
void pauseMotorI2C();
void resumeMotorI2C();

#endif // MOTOR_CONTROL_H
