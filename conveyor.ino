#include <WiFi.h>
#include <WebServer.h>
#include "web.h"

const int ENB = 25, IN3 = 27, IN4 = 26;
const int IR_RUN = 19, IR_WAIT = 5, IR_END = 18;
const unsigned long WAIT_TIME = 5000;

WebServer server(80);
bool running = false, waiting = false, atEnd = false;
bool last19 = false, last5 = false, last18 = false;
unsigned long stopTime = 0, runId = 0;

void sendStatus() {
  const char* state = waiting ? "WAIT_RESULT" : running ? "MOVING" : atEnd ? "END" : "IDLE";
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.send(200, "application/json",
              String("{\"state\":\"") + state + "\",\"runId\":" + runId + "}");
}

void page(const char* type, const uint8_t* data, size_t len) {
  server.sendHeader("Content-Encoding", "gzip");
  if (len > 100000) server.sendHeader("Cache-Control", "max-age=31536000");
  server.send_P(200, type, (const char*)data, len);
}

void setup() {
  Serial.begin(115200);
  pinMode(ENB, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  pinMode(IR_RUN, INPUT);
  pinMode(IR_WAIT, INPUT);
  pinMode(IR_END, INPUT);
  runId = esp_random() % 100000;
  WiFi.softAP("Conveyor", "12345678");
  server.on("/", []() { page("text/html", F0, sizeof(F0)); });
  server.on("/styles.css", []() { page("text/css", F1, sizeof(F1)); });
  server.on("/app.js", []() { page("application/javascript", F2, sizeof(F2)); });
  server.on("/qrcode.min.js", []() { page("application/javascript", F3, sizeof(F3)); });
  server.on("/weva-logo.png", []() { page("image/png", F4, sizeof(F4)); });
  server.on("/tf.min.js", []() { page("application/javascript", F5, sizeof(F5)); });
  server.on("/model.js", []() { page("application/javascript", F6, sizeof(F6)); });
  server.on("/model.json", []() { page("application/json", F7, sizeof(F7)); });
  server.on("/model.bin", []() { page("application/octet-stream", F8, sizeof(F8)); });
  server.on("/api/status", sendStatus);
  server.begin();
}

void loop() {
  server.handleClient();
  bool s19 = digitalRead(IR_RUN) == LOW;
  bool s5  = digitalRead(IR_WAIT) == LOW;
  bool s18 = digitalRead(IR_END) == LOW;

  if (s19 && !last19) { running = true; atEnd = false; }
  if (running && !waiting && s5 && !last5) { waiting = true; stopTime = millis(); runId++; }
  if (waiting && millis() - stopTime >= WAIT_TIME) waiting = false;
  if (s18 && !last18) { running = false; waiting = false; atEnd = true; }

  last19 = s19; last5 = s5; last18 = s18;

  bool on = running && !waiting;
  digitalWrite(IN3, on ? HIGH : LOW);
  digitalWrite(IN4, LOW);
  digitalWrite(ENB, on ? HIGH : LOW);
  delay(20);
}
