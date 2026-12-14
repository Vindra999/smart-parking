#include <Arduino.h>
#include "parking_logic.h"

int checks = 0, failures = 0;

void expect(bool result, const char* name) {
  checks++;
  if (!result) failures++;
  Serial.printf("%s %02d %s\r\n", result ? "PASS" : "FAIL", checks, name);
}

void setup() {
  Serial.begin(115200);
  Parking p;
  p.update(true, false, false, false, Area::OCCUPIED);
  expect(p.state == State::IDLE, "sesi gagal: tetap tertutup");
  p.update(true, true, false, false, Area::CLEAR);
  expect(p.state == State::ENTERING, "sesi siap: masuk");
  const auto observe = [&p](int cm, bool armMoving = false) {
    p.observeGate(cm);
    p.update(false, true, false, armMoving, readArea(cm));
  };
  observe(100);
  observe(100);
  expect(p.state == State::ENTERING, "gerbang kosong sebelum mobil datang: palang tetap buka");
  observe(10, true);
  observe(10);
  expect(p.state == State::ENTERING, "mobil di bawah palang: palang tetap buka");
  observe(100);
  observe(-1);
  observe(100);
  expect(p.state == State::ENTERING, "gagal baca memutus konfirmasi gerbang kosong");
  observe(100, true);
  expect(p.state == State::ENTERING, "selesaikan gerakan buka sebelum menutup");
  p.update(false, true, false, false, Area::CLEAR);
  expect(p.state == State::WAIT_PAYMENT, "dua bacaan kosong sesudah mobil lewat: tutup masuk");
  p.update(true, false, false, false, Area::CLEAR);
  expect(p.state == State::WAIT_PAYMENT, "tombol menunggu sesi baru siap");
  p.update(true, true, false, false, Area::CLEAR);
  expect(p.state == State::ENTERING, "mobil kedua bisa masuk saat sesi pertama menunggu pembayaran");
  observe(10);
  observe(100);
  observe(100);
  expect(p.state == State::WAIT_PAYMENT, "sesi kedua menunggu pembayaran setelah mobil lewat");
  p.update(false, true, true, true, Area::CLEAR);
  expect(p.state == State::WAIT_PAYMENT, "pembayaran tidak membalik palang yang masih menutup");
  p.update(false, true, true, false, Area::CLEAR);
  observe(100);
  observe(100);
  expect(p.state == State::EXITING, "lunas membuka palang, tunggu mobil di pintu keluar");
  observe(10);
  observe(100);
  observe(10);
  observe(100);
  expect(p.state == State::EXITING, "kendaraan kembali: konfirmasi ulang");
  p.observeGate(100);
  p.update(false, true, false, false, Area::CLEAR, true);
  expect(p.state == State::WAIT_PAYMENT, "sesudah satu mobil keluar, sesi lain tetap menunggu");
  p.update(true, true, false, false, Area::CLEAR);
  expect(p.state == State::ENTERING, "mobil berikutnya bisa masuk saat slot masih tersedia");

  Parking p2;
  p2.update(true, true, false, false, Area::OCCUPIED);
  p2.observeGate(100);
  p2.update(false, true, false, false, Area::CLEAR);
  p2.observeGate(100);
  p2.update(false, true, false, false, Area::CLEAR);
  expect(p2.state == State::WAIT_PAYMENT, "kendaraan di depan sensor saat tombol ditekan");

  ParkingSlots slots;
  expect(slots.available() == 0 && slots.hasUnknown(), "sebelum terbaca: belum ada slot yang dipastikan kosong");
  slots.first = readArea(100, slots.first);
  slots.second = readArea(100, slots.second);
  expect(slots.available() == 2 && !slots.hasUnknown(), "kedua slot kosong");
  slots.first = readArea(10, slots.first);
  expect(slots.available() == 1, "slot pertama terisi");
  slots.second = readArea(10, slots.second);
  expect(slots.available() == 0, "kedua slot terisi");
  slots.first = readArea(17, slots.first);
  expect(slots.available() == 0, "jarak di antara ambang mempertahankan keadaan slot");
  slots.first = readArea(100, slots.first);
  expect(slots.available() == 1, "slot pertama kosong lagi");
  slots.second = readArea(-1, slots.second);
  expect(slots.available() == 1 && slots.hasUnknown(), "slot gagal baca tidak dihitung kosong");
  slots.second = readArea(100, slots.second);
  expect(slots.available() == 2 && !slots.hasUnknown(), "slot pulih");

  Button b;
  expect(!b.pressed(0, true), "tombol belum stabil");
  expect(!b.pressed(39, true), "39 ms belum cukup");
  expect(b.pressed(40, true), "tekanan pertama pada 40 ms");
  expect(!b.pressed(2040, true), "ditahan dua detik: tidak berulang");
  expect(!b.pressed(2100, false), "awal pelepasan bukan tekanan");
  expect(!b.pressed(2110, true), "pantulan pendek tidak menjadi tekanan baru");
  expect(!b.pressed(2150, true), "keadaan tekan tetap menghasilkan satu kejadian");
  expect(!b.pressed(2200, false), "mulai pelepasan stabil");
  expect(!b.pressed(2240, false), "pelepasan stabil bukan tekanan");
  expect(!b.pressed(2300, true), "tekanan kedua menunggu debounce");
  expect(b.pressed(2340, true), "tekanan kedua diterima sekali");

  Serial.printf("LOGIC_SELFTEST %s checks=%d failures=%d\r\n",
      failures ? "FAIL" : "PASS", checks, failures);
}

void loop() { delay(20); }
