#include "hardware.h"
#include "gate_servo.h"
#include "parking_logic.h"
#include <WiFi.h>
#include <ArduinoJson.h>
#include "api_client.h"

Adafruit_SSD1306 display(128, 64, &Wire, -1);
Parking parking;
ParkingSlots slots;
Button button;
GateServo gate;
bool oledReady = false;
String bootId, sessionId;
uint32_t lastSample = 0, lastPoll = 0;
Area gateArea = Area::UNKNOWN;
constexpr uint32_t SONAR_PING_MS = 65;
constexpr int SONAR_PINS[][2] = {
  {TRIG_PIN, ECHO_PIN},
  {SLOT1_TRIG_PIN, SLOT1_ECHO_PIN},
  {SLOT2_TRIG_PIN, SLOT2_ECHO_PIN}
};
uint8_t nextSensor = 0;
bool paid = false, closePending = false;
uint32_t lastWifi = 0;
void paint(State state);

bool sampleSensors(uint32_t now) {
  if (now - lastSample < SONAR_PING_MS) return false;
  lastSample = now;
  const uint8_t sensor = nextSensor;
  nextSensor = (nextSensor + 1) % 3;
  const int cm = distanceCm(SONAR_PINS[sensor][0], SONAR_PINS[sensor][1]);
  if (sensor == 0) {
    const Area previous = gateArea;
    gateArea = readArea(cm, gateArea);
    parking.observeGate(cm);
    rgb(gateArea == Area::OCCUPIED, gateArea == Area::CLEAR, gateArea == Area::UNKNOWN);
    if (gateArea != previous) Serial.printf("SENSOR PALANG cm=%d\r\n", cm);
    return false;
  }

  Area& slot = sensor == 1 ? slots.first : slots.second;
  const Area reading = readArea(cm, slot);
  if (slot == reading) return false;
  slot = reading;
  Serial.printf("SLOT %u cm=%d kosong=%d/2%s\r\n", unsigned(sensor), cm,
      slots.available(), slots.hasUnknown() ? " sensor belum pasti" : "");
  return true;
}

const char* stateName(State state) {
  switch (state) {
    case State::IDLE: return "KOSONG";
    case State::ENTERING: return "MASUK";
    case State::WAIT_PAYMENT: return "TUNGGU_BAYAR";
    case State::EXITING: return "KELUAR";
  }
  return "GALAT";
}

int api(const String& path, const String& body, String& reply) {
  return requestApi(path, body, reply);
}

bool createSession() {
  JsonDocument request;
  request["device_id"] = DEVICE_ID; request["boot_id"] = bootId;
  String body, reply; serializeJson(request, body);
  int code = api("/api/sessions", body, reply);
  JsonDocument json;
  if ((code != 200 && code != 201) || deserializeJson(json, reply) ||
      !json["id"].is<int>() || json["status"] != "pending") {
    Serial.printf("SESI gagal http=%d; tekan lagi setelah server siap.\r\n", code);
    return false;
  }
  sessionId = String(json["id"].as<int>());
  Serial.printf("SESI id=%s URL=%s%s\r\n", sessionId.c_str(), QR_BASE, sessionId.c_str());
  return true;
}

bool checkPayment() {
  String reply;
  int code = api("/api/sessions/" + sessionId, "", reply);
  JsonDocument json;
  if (code != 200 || deserializeJson(json, reply)) {
    Serial.printf("BAYAR belum dapat dibaca http=%d\r\n", code);
    return false;
  }
  bool valid = json["id"].is<int>() && String(json["id"].as<int>()) == sessionId &&
      json["device_id"] == DEVICE_ID && json["boot_id"] == bootId &&
      json["status"] == "paid" && json["amount"].is<int>() &&
      json["amount"].as<int>() == PRICE && json["currency"] == "IDR";
  Serial.printf("BAYAR id=%s status=%s cocok=%s\r\n", sessionId.c_str(),
      json["status"].as<const char*>() ?: "?", valid ? "YA" : "TIDAK");
  return valid;
}

void closeSession() {
  if (!closePending) return;
  String reply;
  int code = api("/api/sessions/" + sessionId + "/close", "{}", reply);
  if (code == 200) {
    closePending = false; sessionId = ""; bootId = String(esp_random(), HEX);
    paint(parking.state);
    Serial.println("SESI ditutup; tombol siap untuk sesi baru.");
  }
  else Serial.printf("Tutup sesi belum terkirim http=%d; akan dicoba ulang.\r\n", code);
}

void paint(State state) {
  bool open = state == State::ENTERING || state == State::EXITING;
  gate.moveTo(open ? OPEN_ANGLE : CLOSED_ANGLE, millis());
  if (!oledReady) return;
  if (state == State::WAIT_PAYMENT) {
    if (showQr(display, String(QR_BASE) + sessionId, slots.available(), slots.hasUnknown())) return;
    Serial.println("QR terlalu panjang; lihat URL pada Serial Monitor.");
  }
  display.clearDisplay(); display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0); display.println(stateName(state));
  display.printf("Slot kosong: %d/2%s\n\n", slots.available(), slots.hasUnknown() ? " ?" : "");
  if (state == State::IDLE) display.println(closePending ? "Menyelesaikan sesi\nTunggu sebentar" : "Tekan MASUK");
  if (state == State::ENTERING || state == State::EXITING) display.println("Lewati palang");
  if (state == State::WAIT_PAYMENT) display.println("Lihat URL pada Serial");
  display.display();
}

void setup() {
  Serial.begin(115200); beginPins();
  gate.begin();
  Wire.begin(SDA_PIN, SCL_PIN);
  oledReady = display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  if (!oledReady) Serial.println("GALAT OLED; baca status pada Serial.");
  bootId = String(esp_random(), HEX);
  WiFi.mode(WIFI_STA); WiFi.setAutoReconnect(true); WiFi.begin("Wokwi-GUEST", "");
  startApiClock();
  paint(parking.state);
  Serial.println("TAHAP 5 SIAP: KOSONG. Tekan MASUK setelah Laravel siap.");
}

void loop() {
  uint32_t now = millis();
  gate.update(now);
  if (WiFi.status() != WL_CONNECTED && now - lastWifi >= 15000) {
    lastWifi = now; WiFi.reconnect();
  }
  const bool slotsChanged = sampleSensors(now);
  bool press = button.pressed(now, digitalRead(BUTTON_PIN) == LOW);
  bool ready = !closePending;
  if (parking.state == State::IDLE && press && closePending)
    Serial.println("Tutup sesi tertunda; tunggu server sebelum mulai sesi baru.");
  if (parking.state == State::IDLE && press && ready) ready = createSession();
  // Tunggu palang berhenti sebelum permintaan HTTP yang dapat menahan loop.
  if (!gate.moving() && now - lastPoll >= 2000) {
    lastPoll = now;
    if (parking.state == State::WAIT_PAYMENT) paid = checkPayment();
    if (closePending) closeSession();
  }
  State before = parking.state;
  parking.update(press, ready, paid, gate.moving(), gateArea);
  if (before != parking.state) {
    Serial.printf("STATE %s -> %s id=%s\r\n", stateName(before),
        stateName(parking.state), sessionId.c_str());
    if (parking.state == State::IDLE) { paid = false; closePending = true; }
    paint(parking.state);
  } else if (slotsChanged) {
    paint(parking.state);
  }
  delay(2);
}
