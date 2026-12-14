#include <math.h>
#include "wokwi-api.h"
#include "../include/gate_calibration.h"

enum {
  WIDTH = 184,
  HEIGHT = 156,
  PIVOT_X = 29,
  PIVOT_Y = 137,
  ARM_LENGTH = 126,
  ARM_HALF_WIDTH = 5
};

static uint32_t frame[WIDTH * HEIGHT];
static buffer_t screen;
static uint64_t pulse_start;
static bool pulse_started;
static int displayed_angle = -1;

static uint32_t rgba(uint32_t rgb) {
  return 0xff000000u | ((rgb & 0xffu) << 16) | (rgb & 0xff00u) | (rgb >> 16);
}

static void rectangle(int left, int top, int width, int height, uint32_t color) {
  for (int y = top; y < top + height; ++y) {
    for (int x = left; x < left + width; ++x) frame[y * WIDTH + x] = color;
  }
}

static void draw_gate(int angle) {
  if (angle == displayed_angle) return;
  displayed_angle = angle;

  rectangle(0, 0, WIDTH, HEIGHT, rgba(0xd7dbdc));
  rectangle(43, 0, 118, HEIGHT, rgba(0x474f56));
  rectangle(44, 0, 2, HEIGHT, rgba(0xc5cbd0));
  rectangle(158, 0, 2, HEIGHT, rgba(0xc5cbd0));
  for (int y = 6; y + 13 <= HEIGHT; y += 24) {
    rectangle(101, y, 2, 13, rgba(0xb5bec4));
  }
  rectangle(17, 128, 24, 28, rgba(0x27313a));
  rectangle(19, 132, 4, 20, rgba(0x596775));
  rectangle(156, 132, 9, 19, rgba(0x27313a));

  const float radians = angle * (3.14159265359f / 180.0f);
  const float along_x = sinf(radians);
  const float along_y = -cosf(radians);
  const uint32_t red = rgba(0xcc2336);
  const uint32_t white = rgba(0xfff9ee);
  for (int y = 0; y < HEIGHT; ++y) {
    for (int x = 0; x < WIDTH; ++x) {
      const int dx = x - PIVOT_X;
      const int dy = y - PIVOT_Y;
      const float along = dx * along_x + dy * along_y;
      const float across = dy * along_x - dx * along_y;
      if (along >= 0 && along <= ARM_LENGTH && fabsf(across) <= ARM_HALF_WIDTH) {
        frame[y * WIDTH + x] = (int)along / 14 % 2 == 0 ? red : white;
      }
    }
  }
  rectangle(PIVOT_X - 5, PIVOT_Y - 5, 11, 11, rgba(0x27313a));
  rectangle(PIVOT_X - 2, PIVOT_Y - 2, 5, 5, rgba(0xc5cbd0));
  buffer_write(screen, 0, frame, sizeof(frame));
}

static void pwm_changed(void *user_data, pin_t pin, uint32_t value) {
  (void)user_data;
  (void)pin;
  const uint64_t now = get_sim_nanos();
  if (value == HIGH) {
    pulse_start = now;
    pulse_started = true;
    return;
  }
  if (!pulse_started) return;
  pulse_started = false;
  const uint64_t elapsed = now - pulse_start;
  if (elapsed < 500000 || elapsed > 2500000) return;

  // Clamp the calibrated endpoints, including PWM quantization on the ESP32.
  const int width = (int)((elapsed + 500) / 1000);
  const int span = CLOSED_PULSE_US - OPEN_PULSE_US;
  const int offset = width - OPEN_PULSE_US;
  int angle = (offset * CLOSED_ANGLE + span / 2) / span;
  if (angle < OPEN_ANGLE) angle = OPEN_ANGLE;
  if (angle > CLOSED_ANGLE) angle = CLOSED_ANGLE;
  draw_gate(angle);
}

void chip_init(void) {
  uint32_t width, height;
  screen = framebuffer_init(&width, &height);
  pin_init("GND", INPUT);
  pin_init("V+", INPUT);
  const pin_t pwm = pin_init("PWM", INPUT_PULLDOWN);
  const pin_watch_config_t watch = {.edge = BOTH, .pin_change = pwm_changed};
  pin_watch(pwm, &watch);
  draw_gate(CLOSED_ANGLE);
}
