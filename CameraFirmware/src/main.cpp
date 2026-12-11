#include <Arduino.h>
#include <WiFi.h>
#include "esp_camera.h"
#include "esp_http_server.h"
#include "CameraPins.h"
#include "CameraSecrets.h"

static httpd_handle_t cameraHttpd = nullptr;

static esp_err_t statusHandler(httpd_req_t *req) {
  const String body = String("TitanForge ESP32-CAM online\nIP=") + WiFi.localIP().toString() + "\nStream=/stream\n";
  httpd_resp_set_type(req, "text/plain");
  return httpd_resp_send(req, body.c_str(), body.length());
}

static esp_err_t streamHandler(httpd_req_t *req) {
  static const char *CONTENT_TYPE = "multipart/x-mixed-replace;boundary=frame";
  static const char *BOUNDARY = "\r\n--frame\r\n";
  static const char *PART = "Content-Type: image/jpeg\r\nContent-Length: %u\r\n\r\n";
  char part[80];

  httpd_resp_set_type(req, CONTENT_TYPE);
  httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");

  while (true) {
    camera_fb_t *fb = esp_camera_fb_get();
    if (!fb) return ESP_FAIL;

    esp_err_t res = httpd_resp_send_chunk(req, BOUNDARY, strlen(BOUNDARY));
    if (res == ESP_OK) {
      const int n = snprintf(part, sizeof(part), PART, static_cast<unsigned>(fb->len));
      res = httpd_resp_send_chunk(req, part, n);
    }
    if (res == ESP_OK) {
      res = httpd_resp_send_chunk(req, reinterpret_cast<const char *>(fb->buf), fb->len);
    }
    esp_camera_fb_return(fb);
    if (res != ESP_OK) break;
    delay(1);
  }
  return ESP_OK;
}

static void startCameraServer() {
  httpd_config_t config = HTTPD_DEFAULT_CONFIG();
  config.server_port = 80;
  config.ctrl_port = 32768;

  httpd_uri_t statusUri = {};
  statusUri.uri = "/status";
  statusUri.method = HTTP_GET;
  statusUri.handler = statusHandler;

  httpd_uri_t streamUri = {};
  streamUri.uri = "/stream";
  streamUri.method = HTTP_GET;
  streamUri.handler = streamHandler;

  if (httpd_start(&cameraHttpd, &config) == ESP_OK) {
    httpd_register_uri_handler(cameraHttpd, &statusUri);
    httpd_register_uri_handler(cameraHttpd, &streamUri);
  }
}

void setup() {
  Serial.begin(115200);
  delay(500);

  camera_config_t config = cameraConfig();
  const esp_err_t cameraResult = esp_camera_init(&config);
  if (cameraResult != ESP_OK) {
    Serial.printf("Camera init failed: 0x%x\n", cameraResult);
    return;
  }

  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.begin(CAMERA_WIFI_SSID, CAMERA_WIFI_PASSWORD);
  Serial.print("Connecting to Wi-Fi");
  const uint32_t started = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - started < 20000) {
    delay(400);
    Serial.print(".");
  }
  Serial.println();

  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Wi-Fi unavailable. Restart after checking CameraSecrets.h.");
    return;
  }

  Serial.print("Camera IP: ");
  Serial.println(WiFi.localIP());
  Serial.print("MJPEG URL: http://");
  Serial.print(WiFi.localIP());
  Serial.println("/stream");
  startCameraServer();
}

void loop() {
  delay(1000);
}
