// main.cpp

#include <Arduino.h>
#include <WiFi.h>
#include <ESPmDNS.h>
#include "soc/soc.h"
#include "soc/rtc_cntl_reg.h"

#include "config.h"
#include "motor_control.h"
#include "camera_setup.h"
#include "web_server.h"

// WiFi Configuration
const char *ssid = "Galaxy_s21";
const char *password = "parth@00013";

// Server state
bool serversStarted = false;


void setup()
{
  WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG, 0);
  Serial.begin(115200);
  Serial.setDebugOutput(false);

  // Initialize motors
  initMotors();

  // Initialize camera
  if (!initCamera())
  {
    Serial.println("Camera init failed — continuing without camera");
  }

  // Initialize WiFi
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.setAutoReconnect(true);
  WiFi.setTxPower(WIFI_POWER_15dBm);
  WiFi.begin(ssid, password);

  Serial.print("Connecting to WiFi");
  int attempts = 0;
  
  while (WiFi.status() != WL_CONNECTED && attempts < 40)
  {
    delay(500);
    Serial.print(".");
    attempts++;
  }

  if (WiFi.status() == WL_CONNECTED)
  {
    Serial.println("\nWiFi connected!");
    Serial.print("Local IP: http://");
    Serial.println(WiFi.localIP());

    // Initialize mDNS
    if (MDNS.begin("robot")) {
      Serial.println("mDNS: http://robot.local");
      MDNS.addService("http", "tcp", 80);
    }

    startWebServer();
    serversStarted = true;
  }
  else
  {
    Serial.println("\nWiFi connect FAILED — will retry in loop");
  }
}


void loop()
{
  // WiFi auto-reconnect
  static unsigned long lastCheck = 0;
  if (millis() - lastCheck > 10000)
  {
    lastCheck = millis();
    if (WiFi.status() != WL_CONNECTED)
    {
      Serial.println("WiFi lost — reconnecting...");
      WiFi.disconnect();
      WiFi.begin(ssid, password);

      int attempts = 0;
      while (WiFi.status() != WL_CONNECTED && attempts < 20)
      {
        delay(500);
        Serial.print(".");
        attempts++;
      }

      if (WiFi.status() == WL_CONNECTED)
      {
        Serial.println("\nWiFi reconnected!");
        Serial.print("IP: http://");
        Serial.println(WiFi.localIP());
        if (!serversStarted)
        {
          startWebServer();
          serversStarted = true;
        }
      }
      else
      {
        Serial.println("\nReconnect failed — will retry");
      }
    }
  }
  checkMotorWatchdog();
  delay(1);
}