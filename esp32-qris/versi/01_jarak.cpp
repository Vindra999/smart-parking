#include <Arduino.h>
#include "config.h"

int bacaJarak() {
  digitalWrite(TRIG_PIN, LOW); delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH); delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  unsigned long durasi = pulseIn(ECHO_PIN, HIGH, 30000);
  return durasi ? int(durasi / 58.2f) : -1;
}

void setup() {
  Serial.begin(115200);
  pinMode(TRIG_PIN, OUTPUT); pinMode(ECHO_PIN, INPUT);
  pinMode(RED_PIN, OUTPUT); pinMode(GREEN_PIN, OUTPUT); pinMode(BLUE_PIN, OUTPUT);
  Serial.println("TAHAP 1: ubah distance pada HC-SR04.");
}

void loop() {
  int cm = bacaJarak();
  bool valid = cm > 0;
  bool occupied = valid && cm <= OCCUPIED_CM;
  digitalWrite(RED_PIN, occupied);
  digitalWrite(GREEN_PIN, valid && !occupied);
  digitalWrite(BLUE_PIN, !valid);
  Serial.printf("JARAK cm=%d status=%s\r\n", cm,
      !valid ? "GALAT" : occupied ? "TERISI" : "KOSONG");
  delay(300);
}
