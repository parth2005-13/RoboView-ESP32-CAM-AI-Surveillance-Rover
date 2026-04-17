// motor_control.cpp

#include "motor_control.h"
#include "config.h"
#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>
#include "driver/gpio.h"

// PCA9685 instance
static Adafruit_PWMServoDriver pca = Adafruit_PWMServoDriver(PCA9685_ADDR);

// Current speed
static int motorSpeed = 70;

// Convert speed to PWM
static int speedToPWM(int spd)
{
  return map(spd, 0, 100, 0, 4095);
}

// Set channel state
static void setChannel(uint8_t ch, bool state)
{
  if (state)
  {
    pca.setPWM(ch, 4096, 0); // Full ON
  }
  else
  {
    pca.setPWM(ch, 0, 4096); // Full OFF
  }
}

// Set enable channels
static void applySpeed()
{
  pca.setPWM(ENA_CH, 0, speedToPWM(motorSpeed));
  pca.setPWM(ENB_CH, 0, speedToPWM(motorSpeed));
}



void initMotors()
{
  Wire.begin(I2C_SDA, I2C_SCL);
  pca.begin();
  pca.setPWMFreq(100);
  stopMotors();
  Serial.println("=== PCA9685 Channel Map ===");
  Serial.printf("  ENA(Left Speed)  = CH%d\n", ENA_CH);
  Serial.printf("  IN1(Left DirA)   = CH%d\n", IN1_CH);
  Serial.printf("  IN2(Left DirB)   = CH%d\n", IN2_CH);
  Serial.printf("  ENB(Right Speed) = CH%d\n", ENB_CH);
  Serial.printf("  IN3(Right DirA)  = CH%d\n", IN3_CH);
  Serial.printf("  IN4(Right DirB)  = CH%d\n", IN4_CH);
  Serial.println("==========================");
  Serial.println("PCA9685 ready");
}

void stopMotors()
{
  pca.setPWM(ENA_CH, 0, 0);
  pca.setPWM(ENB_CH, 0, 0);
  setChannel(IN1_CH, false);
  setChannel(IN2_CH, false);
  setChannel(IN3_CH, false);
  setChannel(IN4_CH, false);
}

void moveForward()
{
  setChannel(IN1_CH, false);
  setChannel(IN2_CH, true);
  setChannel(IN3_CH, true);
  setChannel(IN4_CH, false);
  applySpeed();
  Serial.printf("FORWARD: Speed=%d%%\n", motorSpeed);
}

void moveBackward()
{
  setChannel(IN1_CH, true);
  setChannel(IN2_CH, false);
  setChannel(IN3_CH, false);
  setChannel(IN4_CH, true);
  applySpeed();
  Serial.printf("BACKWARD: Speed=%d%%\n", motorSpeed);
}

void turnLeft()
{
  setChannel(IN1_CH, true);
  setChannel(IN2_CH, false);
  setChannel(IN3_CH, true);
  setChannel(IN4_CH, false);
  applySpeed();
}

void turnRight()
{
  setChannel(IN1_CH, false);
  setChannel(IN2_CH, true);
  setChannel(IN3_CH, false);
  setChannel(IN4_CH, true);
  applySpeed();
}

void setMotorSpeed(int speed)
{
  if (speed >= 0 && speed <= 100)
  {
    motorSpeed = speed;
  }
}

int getMotorSpeed()
{
  return motorSpeed;
}

// Motor Watchdog
static unsigned long lastCommandTime = 0;
static bool motorsActive = false;

// Rotation state
static bool rotationActive = false;
static unsigned long rotationEndTime = 0;

void feedMotorWatchdog()
{
  lastCommandTime = millis();
  motorsActive = true;
}

void checkMotorWatchdog()
{
  if (rotationActive)
  {
    if (millis() >= rotationEndTime)
    {
      rotationActive = false;
      stopMotors();
      Serial.println("Rotation complete");
    }
    return;
  }

  if (motorsActive && (millis() - lastCommandTime > 500))
  {
    stopMotors();
    motorsActive = false;
    Serial.println("Watchdog: auto-stop (no command)");
  }
}

// Angle Rotation
static int rotationMs360 = 2000;

void setRotationCalibration(int ms)
{
  if (ms > 0 && ms < 30000)
  {
    rotationMs360 = ms;
  }
}

int getRotationCalibration()
{
  return rotationMs360;
}

void rotateByAngle(int degrees)
{
  if (degrees == 0) return;

  int absDeg = abs(degrees);
  unsigned long spinTime = (unsigned long)rotationMs360 * absDeg / 360;

  Serial.printf("Rotate %d° → %lu ms\n", degrees, spinTime);

  if (degrees > 0) turnRight();
  else             turnLeft();

  rotationActive = true;
  rotationEndTime = millis() + spinTime;
  feedMotorWatchdog();
}

// I2C Pause/Resume
void pauseMotorI2C()
{
  stopMotors();
  Wire.end();

  gpio_reset_pin(GPIO_NUM_14);
  gpio_reset_pin(GPIO_NUM_15);
  Serial.println("I2C paused — GPIO 14/15 free");
}

void resumeMotorI2C()
{
  Wire.begin(I2C_SDA, I2C_SCL);
  pca.begin();
  pca.setPWMFreq(100);
  stopMotors();
  Serial.println("I2C resumed — motors ready");
}
