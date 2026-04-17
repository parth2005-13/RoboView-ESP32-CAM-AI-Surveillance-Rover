// web_server.cpp

#include "web_server.h"
#include "web_ui.h"
#include "motor_control.h"
#include "sd_card.h"
#include "esp_camera.h"
#include "esp_http_server.h"
#include "img_converters.h"
#include "ml_pipeline.h"
#include <Arduino.h>

// MJPEG Constants
#define PART_BOUNDARY "123456789000000000000987654321"
static const char *_STREAM_CONTENT_TYPE = "multipart/x-mixed-replace;boundary=" PART_BOUNDARY;
static const char *_STREAM_BOUNDARY = "\r\n--" PART_BOUNDARY "\r\n";
static const char *_STREAM_PART = "Content-Type: image/jpeg\r\nContent-Length: %u\r\n\r\n";

static httpd_handle_t camera_httpd = NULL;
static httpd_handle_t stream_httpd = NULL;

// Web UI Handler
static esp_err_t index_handler(httpd_req_t *req)
{
  httpd_resp_set_type(req, "text/html");
  return httpd_resp_send(req, (const char *)INDEX_HTML, strlen(INDEX_HTML));
}

// MJPEG Handler
static esp_err_t stream_handler(httpd_req_t *req)
{
  camera_fb_t *fb = NULL;
  esp_err_t res = ESP_OK;
  size_t _jpg_buf_len = 0;
  uint8_t *_jpg_buf = NULL;
  char part_buf[64];

  res = httpd_resp_set_type(req, _STREAM_CONTENT_TYPE);
  if (res != ESP_OK) return res;

  static uint8_t ml_frame_counter = 0;

  while (true)
  {
    fb = esp_camera_fb_get();
    if (!fb) { res = ESP_FAIL; }
    else
    {
      // Run ML
      if (++ml_frame_counter >= 6) {
        ml_frame_counter = 0;
        run_machine_learning(fb);
      }

      if (fb->format != PIXFORMAT_JPEG)
      {
        bool ok = frame2jpg(fb, 80, &_jpg_buf, &_jpg_buf_len);
        esp_camera_fb_return(fb); fb = NULL;
        if (!ok) res = ESP_FAIL;
      }
      else { _jpg_buf_len = fb->len; _jpg_buf = fb->buf; }
    }
    if (res == ESP_OK)
      res = httpd_resp_send_chunk(req, (snprintf(part_buf, 64, _STREAM_PART, _jpg_buf_len), part_buf), strlen(part_buf));
    if (res == ESP_OK)
      res = httpd_resp_send_chunk(req, (const char *)_jpg_buf, _jpg_buf_len);
    if (res == ESP_OK)
      res = httpd_resp_send_chunk(req, _STREAM_BOUNDARY, strlen(_STREAM_BOUNDARY));
    if (fb) { esp_camera_fb_return(fb); fb = NULL; _jpg_buf = NULL; }
    else if (_jpg_buf) { free(_jpg_buf); _jpg_buf = NULL; }
    if (res != ESP_OK) break;
  }
  return res;
}

// Motor Commands Handler
static esp_err_t cmd_handler(httpd_req_t *req)
{
  char *buf;
  size_t buf_len;
  char variable[32] = {0};
  char value[16] = {0};

  buf_len = httpd_req_get_url_query_len(req) + 1;
  if (buf_len > 1)
  {
    buf = (char *)malloc(buf_len);
    if (!buf) { httpd_resp_send_500(req); return ESP_FAIL; }
    if (httpd_req_get_url_query_str(req, buf, buf_len) == ESP_OK)
    {
      httpd_query_key_value(buf, "go", variable, sizeof(variable));
      httpd_query_key_value(buf, "val", value, sizeof(value));
    }
    free(buf);
  }
  else { httpd_resp_send_404(req); return ESP_FAIL; }

  if (!strcmp(variable, "forward"))       { moveForward();  feedMotorWatchdog(); }
  else if (!strcmp(variable, "backward")) { moveBackward(); feedMotorWatchdog(); }
  else if (!strcmp(variable, "left"))     { turnLeft();     feedMotorWatchdog(); }
  else if (!strcmp(variable, "right"))    { turnRight();    feedMotorWatchdog(); }
  else if (!strcmp(variable, "stop"))     { stopMotors(); }
  else if (!strcmp(variable, "speed"))    { setMotorSpeed(atoi(value)); }
  else if (!strcmp(variable, "rotate"))   { int a = atoi(value); if (a) rotateByAngle(a); }
  else if (!strcmp(variable, "calibrate")) { setRotationCalibration(atoi(value)); }

  httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
  httpd_resp_set_hdr(req, "Connection", "close");
  return httpd_resp_send(req, NULL, 0);
}

// Photo Capture Handler
static esp_err_t capture_handler(httpd_req_t *req)
{
  bool ok = capturePhotoToSD();
  httpd_resp_set_type(req, "application/json");
  httpd_resp_set_hdr(req, "Connection", "close");
  char resp[128];
  if (ok)
    snprintf(resp, sizeof(resp), "{\"ok\":true,\"count\":%d}", getPhotoCount());
  else
    snprintf(resp, sizeof(resp), "{\"ok\":false,\"error\":\"%s\"}", getLastError());
  return httpd_resp_send(req, resp, strlen(resp));
}

// Photo List Handler
static esp_err_t photos_handler(httpd_req_t *req)
{
  servePhotoList((void *)req);
  return ESP_OK;
}

// Serve Photo Handler
static esp_err_t photo_handler(httpd_req_t *req)
{
  char buf[32] = {0};
  if (httpd_req_get_url_query_len(req) > 0)
  {
    httpd_req_get_url_query_str(req, buf, sizeof(buf));
    char num_str[8] = {0};
    httpd_query_key_value(buf, "n", num_str, sizeof(num_str));
    int num = atoi(num_str);
    if (num > 0) { servePhoto((void *)req, num); return ESP_OK; }
  }
  httpd_resp_send_404(req);
  return ESP_OK;
}

// Delete Photos Handler
static esp_err_t delete_handler(httpd_req_t *req)
{
  bool ok = deleteAllPhotos();
  httpd_resp_set_type(req, "application/json");
  httpd_resp_set_hdr(req, "Connection", "close");
  const char *r = ok ? "{\"ok\":true}" : "{\"ok\":false}";
  return httpd_resp_send(req, r, strlen(r));
}

// ML Data Handler
static esp_err_t ml_data_handler(httpd_req_t *req)
{
  httpd_resp_set_type(req, "application/json");
  httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
  httpd_resp_set_hdr(req, "Connection", "close");
  
  char json_resp[512];
  int offset = snprintf(json_resp, sizeof(json_resp), "[");
  
  for(int i=0; i<num_latest_detections; i++) {
    offset += snprintf(json_resp + offset, sizeof(json_resp) - offset,
      "%s{\"label\":\"%s\", \"x\":%d, \"y\":%d, \"conf\":%.2f}",
      (i == 0) ? "" : ",",
      latest_detections[i].label,
      latest_detections[i].x,
      latest_detections[i].y,
      latest_detections[i].value
    );
  }
  snprintf(json_resp + offset, sizeof(json_resp) - offset, "]");
  
  return httpd_resp_send(req, json_resp, strlen(json_resp));
}

// Single Frame Handler
static esp_err_t frame_handler(httpd_req_t *req)
{
  camera_fb_t *fb = esp_camera_fb_get();
  if (!fb) { httpd_resp_send_500(req); return ESP_FAIL; }
  
  static uint8_t ml_frame_counter = 0;
  if (++ml_frame_counter >= 3) {
    ml_frame_counter = 0;
    run_machine_learning(fb);
  }

  esp_err_t res = ESP_OK;
  size_t _jpg_buf_len = fb->len;
  uint8_t *_jpg_buf = fb->buf;
  bool ok = true;

  if (fb->format != PIXFORMAT_JPEG) {
    ok = frame2jpg(fb, 80, &_jpg_buf, &_jpg_buf_len);
  }

  if (ok && res == ESP_OK) {
    httpd_resp_set_type(req, "image/jpeg");
    httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
    res = httpd_resp_send(req, (const char *)_jpg_buf, _jpg_buf_len);
  } else {
    res = ESP_FAIL;
  }

  if (fb->format != PIXFORMAT_JPEG && _jpg_buf) { free(_jpg_buf); }
  esp_camera_fb_return(fb);
  return res;
}

// Flashlight Handler
#define FLASH_LED_PIN GPIO_NUM_4
static esp_err_t flashlight_handler(httpd_req_t *req)
{
  
  char buf[32] = {0};
  if (httpd_req_get_url_query_len(req) > 0)
  {
    httpd_req_get_url_query_str(req, buf, sizeof(buf));
    char stateStr[8] = {0};
    httpd_query_key_value(buf, "v", stateStr, sizeof(stateStr));
    int state = atoi(stateStr);
    

    gpio_reset_pin(FLASH_LED_PIN);
    gpio_set_direction(FLASH_LED_PIN, GPIO_MODE_OUTPUT);
    gpio_set_level(FLASH_LED_PIN, state);
  }
  
  httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
  httpd_resp_set_hdr(req, "Connection", "close");
  return httpd_resp_send(req, NULL, 0);
}

// Start servers
void startWebServer()
{
  httpd_config_t config = HTTPD_DEFAULT_CONFIG();
  config.server_port = 80;
  config.max_open_sockets = 7;
  config.max_uri_handlers = 12;
  config.lru_purge_enable = true;

  httpd_uri_t uris[] = {
    {"/",              HTTP_GET, index_handler,      NULL},
    {"/action",        HTTP_GET, cmd_handler,        NULL},
    {"/capture",       HTTP_GET, capture_handler,    NULL},
    {"/photos",        HTTP_GET, photos_handler,     NULL},
    {"/photo",         HTTP_GET, photo_handler,      NULL},
    {"/delete_photos", HTTP_GET, delete_handler,     NULL},
    {"/ml_data",       HTTP_GET, ml_data_handler,    NULL},
    {"/frame",         HTTP_GET, frame_handler,      NULL},
    {"/flashlight",    HTTP_GET, flashlight_handler, NULL},
  };
  httpd_uri_t stream_uri = {"/stream", HTTP_GET, stream_handler, NULL};

  if (httpd_start(&camera_httpd, &config) == ESP_OK)
  {
    for (int i = 0; i < 9; i++)
      httpd_register_uri_handler(camera_httpd, &uris[i]);
    Serial.println("HTTP server on port 80");
  }

  httpd_config_t sc = HTTPD_DEFAULT_CONFIG();
  sc.server_port = 81;
  sc.ctrl_port = config.ctrl_port + 1;
  sc.max_open_sockets = 2;
  sc.lru_purge_enable = true;

  if (httpd_start(&stream_httpd, &sc) == ESP_OK)
  {
    httpd_register_uri_handler(stream_httpd, &stream_uri);
    Serial.println("Stream server on port 81");
  }
  else
    Serial.println("Stream server FAILED!");
}
