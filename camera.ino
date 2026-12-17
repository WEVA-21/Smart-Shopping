// Pins: ESP32-S3-EYE / Freenove ESP32-S3-WROOM CAM
#include "esp_camera.h"
#include <WiFi.h>
#include <WebServer.h>

const char* SSID = "Conveyor";
const char* PASS = "12345678";
WebServer server(80);

void capture() {
  camera_fb_t* fb = esp_camera_fb_get();
  if (fb) { esp_camera_fb_return(fb); fb = esp_camera_fb_get(); }  // ارمي الصورة القديمة
  server.sendHeader("Access-Control-Allow-Origin", "*");
  if (!fb) { server.send(503, "text/plain", "no image"); return; }
  server.send_P(200, "image/jpeg", (const char*)fb->buf, fb->len);
  esp_camera_fb_return(fb);
}

void setup() {
  Serial.begin(115200);
  camera_config_t c = {};
  c.pin_d0 = 11; c.pin_d1 = 9;  c.pin_d2 = 8;  c.pin_d3 = 10;
  c.pin_d4 = 12; c.pin_d5 = 18; c.pin_d6 = 17; c.pin_d7 = 16;
  c.pin_xclk = 15; c.pin_pclk = 13; c.pin_vsync = 6; c.pin_href = 7;
  c.pin_sccb_sda = 4; c.pin_sccb_scl = 5;
  c.pin_pwdn = -1; c.pin_reset = -1;
  c.ledc_channel = LEDC_CHANNEL_0; c.ledc_timer = LEDC_TIMER_0;
  c.xclk_freq_hz = 20000000;
  c.pixel_format = PIXFORMAT_JPEG;
  c.frame_size = FRAMESIZE_VGA;
  c.jpeg_quality = 12;
  c.fb_count = 1;
  if (esp_camera_init(&c) != ESP_OK) Serial.println("Camera init failed");

  WiFi.config(IPAddress(192,168,4,50), IPAddress(192,168,4,1), IPAddress(255,255,255,0));
  WiFi.begin(SSID, PASS);
  while (WiFi.status() != WL_CONNECTED) delay(300);
  Serial.println(WiFi.localIP());
  server.on("/capture.jpg", capture);
  server.begin();
}

void loop() {
  server.handleClient();
}
