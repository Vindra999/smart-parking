#pragma once
#include <stdint.h>
#include "config.h"

enum class State { IDLE, ENTERING, WAIT_PAYMENT, EXITING };
enum class Area { UNKNOWN, OCCUPIED, CLEAR };

inline Area readArea(int cm, Area previous = Area::UNKNOWN) {
  if (cm <= 0) return Area::UNKNOWN;
  if (cm <= OCCUPIED_CM) return Area::OCCUPIED;
  if (cm >= CLEAR_CM) return Area::CLEAR;
  return previous;
}

struct ParkingSlots {
  Area first = Area::UNKNOWN;
  Area second = Area::UNKNOWN;

  int available() const { return (first == Area::CLEAR) + (second == Area::CLEAR); }
  bool hasUnknown() const { return first == Area::UNKNOWN || second == Area::UNKNOWN; }
};

class Parking {
  bool carSeen = false;
  uint8_t clearReadings = 0;

  void startPassage(Area gate) {
    carSeen = gate == Area::OCCUPIED;
    clearReadings = 0;
  }

public:
  State state = State::IDLE;

  void observeGate(int cm) {
    if (state != State::ENTERING && state != State::EXITING) return;
    if (cm > 0 && cm <= OCCUPIED_CM) carSeen = true;
    if (carSeen && cm >= CLEAR_CM) {
      if (clearReadings < 2) ++clearReadings;
    } else {
      clearReadings = 0;
    }
  }

  void update(bool pressed, bool sessionReady, bool paid, bool armMoving, Area gate,
      bool otherSessionsPending = false) {
    if (state == State::IDLE && pressed && sessionReady) {
      state = State::ENTERING;
      startPassage(gate);
    } else if (state == State::WAIT_PAYMENT && paid && !armMoving) {
      state = State::EXITING;
      startPassage(gate);
    } else if (state == State::WAIT_PAYMENT && pressed && sessionReady) {
      state = State::ENTERING;
      startPassage(gate);
    } else if (state == State::ENTERING && !armMoving && clearReadings >= 2) {
      state = State::WAIT_PAYMENT;
    } else if (state == State::EXITING && !armMoving && clearReadings >= 2) {
      state = otherSessionsPending ? State::WAIT_PAYMENT : State::IDLE;
    }
  }
};

class Button {
  bool raw = false, stable = false;
  uint32_t changed = 0;
public:
  bool pressed(uint32_t now, bool down) {
    if (raw != down) { raw = down; changed = now; }
    if (uint32_t(now - changed) < 40 || stable == raw) return false;
    stable = raw;
    return stable;
  }
};
