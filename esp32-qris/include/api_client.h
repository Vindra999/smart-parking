#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <time.h>
#include "config.h"

extern const char parking_https_ca[] asm("_binary_certs_https_ca_pem_start");

inline void startApiClock() {
  if (String(API_BASE).startsWith("https://")) {
    configTime(0, 0, "pool.ntp.org", "time.google.com");
    Serial.println("TLS: sinkronisasi waktu NTP dimulai.");
  }
}

inline int requestApi(const String& path, const String& body, String& reply) {
  reply = "";
  if (WiFi.status() != WL_CONNECTED) return -1;
  String base(API_BASE);
  bool https = base.startsWith("https://");
  if (!https && !base.startsWith("http://")) return -1001;
  if (API_TOKEN[0] && !https) {
    Serial.println("API: token hanya dikirim melalui HTTPS.");
    return -1002;
  }
  if (https && time(nullptr) < 1704067200) {
    Serial.println("TLS: waktu NTP belum siap; permintaan ditunda.");
    return -1000;
  }
  WiFiClient plain;
  WiFiClientSecure secure;
  WiFiClient* client = &plain;
  if (https) {
    secure.setCACert(parking_https_ca);
    secure.setHandshakeTimeout(8);
    client = &secure;
  }
  HTTPClient http;
  http.setConnectTimeout(https ? 5000 : 1500);
  http.setTimeout(https ? 5000 : 1500);
  if (!http.begin(*client, base + path)) return -1003;
  http.addHeader("Content-Type", "application/json");
  if (API_TOKEN[0]) http.addHeader("Authorization", String("Bearer ") + API_TOKEN);
  int code = body.length() ? http.POST(body) : http.GET();
  if (code > 0) reply = http.getString();
  http.end();
  return code;
}
