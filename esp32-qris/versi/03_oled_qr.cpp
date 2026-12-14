#include "hardware.h"
Adafruit_SSD1306 display(128, 64, &Wire, -1);

void setup() {
  Serial.begin(115200);
  Wire.begin(SDA_PIN, SCL_PIN);
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("GALAT: OLED tidak siap.");
    return;
  }
  String url = "https://example.com/parkir";
  bool ok = showQr(display, url);
  Serial.printf("TAHAP 3: QR=%s URL=%s\r\n", ok ? "OK" : "GAGAL", url.c_str());
}
void loop() { delay(10); }
