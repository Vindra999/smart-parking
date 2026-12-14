#include <Arduino.h>
#include "gate_servo.h"
#include "parking_logic.h"

Button button;
GateServo gate;
bool isOpen = false;

void setup() {
  Serial.begin(115200);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  gate.begin();
  Serial.println("TAHAP 2: satu tekan, satu perubahan.");
}

void loop() {
  const uint32_t now = millis();
  if (button.pressed(now, digitalRead(BUTTON_PIN) == LOW)) {
    isOpen = !isOpen;
    gate.moveTo(isOpen ? OPEN_ANGLE : CLOSED_ANGLE, now);
  }
  gate.update(now);
  delay(2);
}
