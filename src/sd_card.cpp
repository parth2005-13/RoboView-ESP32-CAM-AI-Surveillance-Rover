// sd_card.cpp

#include "sd_card.h"
#include "motor_control.h"
#include "esp_camera.h"
#include "esp_http_server.h"
#include "SD_MMC.h"
#include "driver/gpio.h"
#include <Arduino.h>

// State
static String lastError = "";
static int photoCounter = 0;
static bool counterLoaded = false;

// Mount/Unmount
static bool mountSD()
{
  pauseMotorI2C();  // Stop motors + Wire.end() + gpio_reset_pin(14,15)

  // Reset GPIO 2 and 13
  gpio_reset_pin(GPIO_NUM_2);
  gpio_reset_pin(GPIO_NUM_13);

  delay(100);

  Serial.println("Mounting SD_MMC (1-bit)...");

  if (!SD_MMC.begin("/sdcard", true, true))  // 1-bit mode, auto-format
  {
    lastError = "SD mount failed - check card/power";
    Serial.println(lastError);
    resumeMotorI2C();
    return false;
  }

  uint8_t ct = SD_MMC.cardType();
  if (ct == CARD_NONE)
  {
    lastError = "No SD card detected";
    Serial.println(lastError);
    SD_MMC.end();
    resumeMotorI2C();
    return false;
  }

  Serial.printf("SD OK — %lluMB\n", SD_MMC.cardSize() / (1024 * 1024));
  return true;
}

static void unmountSD()
{
  SD_MMC.end();
  delay(50);
  resumeMotorI2C();
}

// Load photo counter
static void loadCounter()
{
  if (counterLoaded) return;

  File root = SD_MMC.open("/photos");
  if (!root || !root.isDirectory())
  {
    SD_MMC.mkdir("/photos");
    photoCounter = 0;
    counterLoaded = true;
    return;
  }

  photoCounter = 0;
  File f = root.openNextFile();
  while (f)
  {
    if (!f.isDirectory())
    {
      String name = String(f.name());
      if (name.startsWith("photo_") && name.endsWith(".jpg"))
      {
        int num = name.substring(6, name.length() - 4).toInt();
        if (num > photoCounter) photoCounter = num;
      }
    }
    f = root.openNextFile();
  }
  counterLoaded = true;
  Serial.printf("Loaded counter: %d photos\n", photoCounter);
}

// Capture
bool capturePhotoToSD()
{
  camera_fb_t *fb = esp_camera_fb_get();
  if (!fb)
  {
    lastError = "Camera capture failed";
    Serial.println(lastError);
    return false;
  }
  Serial.printf("Captured: %u bytes\n", fb->len);

  if (!mountSD())
  {
    esp_camera_fb_return(fb);
    return false;
  }

  loadCounter();
  photoCounter++;

  char path[32];
  snprintf(path, sizeof(path), "/photos/photo_%03d.jpg", photoCounter);

  File file = SD_MMC.open(path, FILE_WRITE);
  if (!file)
  {
    lastError = "File create failed";
    Serial.println(lastError);
    esp_camera_fb_return(fb);
    unmountSD();
    return false;
  }

  file.write(fb->buf, fb->len);
  file.close();
  esp_camera_fb_return(fb);
  Serial.printf("Saved: %s\n", path);

  unmountSD();
  return true;
}

int getPhotoCount() { return photoCounter; }
const char* getLastError() { return lastError.c_str(); }

// List photos
bool servePhotoList(void *httpReq)
{
  httpd_req_t *req = (httpd_req_t *)httpReq;

  if (!mountSD())
  {
    httpd_resp_send_500(req);
    return false;
  }
  loadCounter();

  String json = "[";
  File root = SD_MMC.open("/photos");
  if (root && root.isDirectory())
  {
    bool first = true;
    File f = root.openNextFile();
    while (f)
    {
      if (!f.isDirectory())
      {
        if (!first) json += ",";
        json += "{\"name\":\"" + String(f.name()) + "\",\"size\":" + String(f.size()) + "}";
        first = false;
      }
      f = root.openNextFile();
    }
  }
  json += "]";
  unmountSD();

  httpd_resp_set_type(req, "application/json");
  httpd_resp_set_hdr(req, "Connection", "close");
  httpd_resp_send(req, json.c_str(), json.length());
  return true;
}

// Serve photo
bool servePhoto(void *httpReq, int photoNum)
{
  httpd_req_t *req = (httpd_req_t *)httpReq;

  if (!mountSD())
  {
    httpd_resp_send_500(req);
    return false;
  }

  char path[32];
  snprintf(path, sizeof(path), "/photos/photo_%03d.jpg", photoNum);

  File file = SD_MMC.open(path, FILE_READ);
  if (!file)
  {
    unmountSD();
    httpd_resp_send_404(req);
    return false;
  }

  httpd_resp_set_type(req, "image/jpeg");
  httpd_resp_set_hdr(req, "Connection", "close");

  const size_t BUF = 4096;
  uint8_t *buf = (uint8_t *)malloc(BUF);
  if (!buf) { file.close(); unmountSD(); httpd_resp_send_500(req); return false; }

  while (file.available())
  {
    size_t n = file.read(buf, BUF);
    if (httpd_resp_send_chunk(req, (const char *)buf, n) != ESP_OK) break;
  }
  httpd_resp_send_chunk(req, NULL, 0);

  free(buf);
  file.close();
  unmountSD();
  return true;
}

// Delete all
bool deleteAllPhotos()
{
  if (!mountSD()) return false;

  File root = SD_MMC.open("/photos");
  if (root && root.isDirectory())
  {
    File f = root.openNextFile();
    while (f)
    {
      String p = "/photos/" + String(f.name());
      f = root.openNextFile();
      SD_MMC.remove(p);
    }
  }

  photoCounter = 0;
  counterLoaded = true;
  Serial.println("All photos deleted");
  unmountSD();
  return true;
}
