#pragma once
#include <Arduino.h>
#include "config.h"

class GateServo {
  static constexpr int STEP_DEGREES = 2;
  static constexpr uint32_t STEP_MS = 30;
  int angle = CLOSED_ANGLE;
  int target = CLOSED_ANGLE;
  uint32_t lastStep = 0;

  void writeAngle() const {
    const unsigned long pulse = map(angle, OPEN_ANGLE, CLOSED_ANGLE, OPEN_PULSE_US, CLOSED_PULSE_US);
    ledcWrite(0, (pulse * 4096UL + 10000UL) / 20000UL);
    if (angle == target) Serial.printf("SERVO angle=%d pulse_us=%lu\r\n", angle, pulse);
  }

public:
  void begin() {
    ledcSetup(0, 50, 12);
    ledcAttachPin(SERVO_PIN, 0);
    writeAngle();
  }

  void moveTo(int newTarget, uint32_t now) {
    if (newTarget == target) return;
    target = newTarget;
    lastStep = now;
  }

  bool moving() const { return angle != target; }

  void update(uint32_t now) {
    if (!moving() || now - lastStep < STEP_MS) return;
    lastStep = now;
    angle = target > angle ? min(angle + STEP_DEGREES, target) : max(angle - STEP_DEGREES, target);
    writeAngle();
  }
};
