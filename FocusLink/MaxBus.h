#pragma once
#include <Arduino.h>
#include <Wire.h>

namespace focuslink {

// Both optical modules respond at 0x57. Wire (6/7) is already shared by
// the touch controller and IMU. Only the optical worker uses these buses.
class GreenBus {
  static constexpr uint8_t address = 0x57;
 public:
  bool begin() {
    if (!Wire1.begin(17, 18, 100000)) return false;
    Wire1.setTimeOut(10);
    return true;
  }
  bool write(uint8_t reg, uint8_t value) {
    Wire1.beginTransmission(address);
    Wire1.write(reg);
    Wire1.write(value);
    return Wire1.endTransmission() == 0;
  }
  bool read(uint8_t reg, uint8_t *out, uint8_t count) {
    Wire1.beginTransmission(address);
    Wire1.write(reg);
    if (Wire1.endTransmission(false) != 0 ||
        Wire1.requestFrom(address, count, uint8_t(true)) != count) return false;
    for (uint8_t i = 0; i < count; ++i) {
      int b = Wire1.read();
      if (b < 0) return false;
      out[i] = uint8_t(b);
    }
    return true;
  }
};

// Dedicated single-master software bus for the purple board. HIGH releases
// the open-drain line. Both lines require verified external pull-ups.
class PurpleBus {
  enum : uint8_t { Data = 21, Clock = 33, Write = 0xAE, Read = 0xAF };
  static void waitHalf() { delayMicroseconds(5); }
  static void sda(bool release) { digitalWrite(Data, release ? HIGH : LOW); }
  static void low() { digitalWrite(Clock, LOW); }
  static bool high() {
    digitalWrite(Clock, HIGH);
    const uint32_t start = micros();
    while (!digitalRead(Clock)) if (micros() - start >= 200) return false;
    waitHalf();
    return true;
  }
  static bool stop() {
    low();
    sda(false);
    waitHalf();
    const bool ok = high();
    sda(true);
    waitHalf();
    return ok && digitalRead(Data);
  }
  static bool start(bool recover = false) {
    sda(true);
    waitHalf();
    if (!high()) return false;
    if (!digitalRead(Data) && recover) {
      // A reset during a slave transmission can leave SDA asserted.
      for (int i = 0; i < 9 && !digitalRead(Data); ++i) {
        low();
        waitHalf();
        if (!high()) return false;
      }
      if (!stop()) return false;
    }
    if (!digitalRead(Data)) return false;
    sda(false);
    waitHalf();
    low();
    return true;
  }
  static bool bitOut(bool value) {
    sda(value);
    waitHalf();
    if (!high()) return false;
    low();
    return true;
  }
  static bool put(uint8_t b) {
    for (uint8_t mask = 128; mask; mask >>= 1)
      if (!bitOut(b & mask)) return false;
    sda(true);
    waitHalf();
    if (!high()) return false;
    const bool ack = !digitalRead(Data);
    low();
    return ack;
  }
  static bool get(uint8_t &b, bool last) {
    b = 0;
    sda(true);
    for (int i = 0; i < 8; ++i) {
      waitHalf();
      if (!high()) return false;
      b = uint8_t((b << 1) | digitalRead(Data));
      low();
    }
    return bitOut(last);  // NACK the final byte
  }
 public:
  void begin() {
    pinMode(Data, OUTPUT_OPEN_DRAIN);
    sda(true);
    pinMode(Clock, OUTPUT_OPEN_DRAIN);
    digitalWrite(Clock, HIGH);
  }
  bool write(uint8_t reg, uint8_t value) {
    const bool ok = start(true) && put(Write) && put(reg) && put(value);
    return stop() && ok;
  }
  bool read(uint8_t reg, uint8_t *out, uint8_t count) {
    bool ok = start(true) && put(Write) && put(reg) && start() && put(Read);
    for (uint8_t i = 0; ok && i < count; ++i) ok = get(out[i], i+1 == count);
    return stop() && ok;
  }
};
}  // namespace focuslink
