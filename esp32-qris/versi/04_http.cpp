#include <Arduino.h>
#include <WiFi.h>
#include <ArduinoJson.h>
#include "api_client.h"

void setup() {
  Serial.begin(115200);
  WiFi.begin("Wokwi-GUEST", "");
  startApiClock();
  Serial.println("TAHAP 4: menunggu Wi-Fi; pastikan jalur API sudah siap.");
}

void loop() {
  static uint32_t last = 0;
  if (millis() - last >= 3000) {
    last = millis();
    if (WiFi.status() != WL_CONNECTED) { Serial.println("Wi-Fi belum siap"); return; }
    String body;
    int code = requestApi("/health", "", body);
    JsonDocument json;
    bool ok = code == 200 && !deserializeJson(json, body) && json["status"] == "ok";
    Serial.printf("HEALTH http=%d valid=%s body=%s\r\n", code, ok ? "YA" : "TIDAK", body.c_str());
  }
  delay(2);
}
