#pragma once
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <qrcode.h>
#include "config.h"

inline int distanceCm(int trigPin, int echoPin) {
  digitalWrite(trigPin, LOW); delayMicroseconds(2);
  digitalWrite(trigPin, HIGH); delayMicroseconds(10);
  digitalWrite(trigPin, LOW);
  unsigned long duration = pulseIn(echoPin, HIGH, 30000);
  return duration ? int(duration / 58.2f) : -1;
}

inline void rgb(bool red, bool green, bool blue) {
  digitalWrite(RED_PIN, red); digitalWrite(GREEN_PIN, green);
  digitalWrite(BLUE_PIN, blue);
}

inline void beginPins() {
  pinMode(TRIG_PIN, OUTPUT); pinMode(ECHO_PIN, INPUT);
  pinMode(SLOT1_TRIG_PIN, OUTPUT); pinMode(SLOT1_ECHO_PIN, INPUT);
  pinMode(SLOT2_TRIG_PIN, OUTPUT); pinMode(SLOT2_ECHO_PIN, INPUT);
  pinMode(RED_PIN, OUTPUT); pinMode(GREEN_PIN, OUTPUT);
  pinMode(BLUE_PIN, OUTPUT); pinMode(BUTTON_PIN, INPUT_PULLUP);
}

inline bool showQr(Adafruit_SSD1306& display, const String& text, int available = -1, bool slotUnknown = false) {
  if (text.length() > 53) return false;
  QRCode qr;
  uint8_t data[qrcode_getBufferSize(3)];
  if (qrcode_initText(&qr, data, 3, ECC_LOW, text.c_str()) != 0) return false;
  display.clearDisplay();
  // Four white modules around the symbol; black modules on a white field.
  display.fillRect(0, 0, 37, 37, SSD1306_WHITE);
  for (int y = 0; y < qr.size; y++)
    for (int x = 0; x < qr.size; x++)
      if (qrcode_getModule(&qr, x, y)) display.drawPixel(4+x, 4+y, SSD1306_BLACK);
  display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
  display.setCursor(43, 0); display.println("TIKET PARKIR");
  display.setCursor(43, 13); display.println("Rp 1000");
  display.setCursor(43, 26);
  if (available >= 0) display.printf("Slot %d/2%s", available, slotUnknown ? " ?" : "");
  else display.print("Buka URL");
  display.setCursor(43, 37);
  if (available > 0) display.println("Tekan MASUK");
  else display.println(slotUnknown ? "Tunggu sensor" : "Parkir penuh");
  display.setCursor(0, 46); display.println(text);
  display.display();
  return true;
}
