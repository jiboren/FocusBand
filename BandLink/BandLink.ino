// FocusBand BLE / onboard motion test. ESP32 Arduino 2.0.12, ESP32S3 Dev Module.
// Waveshare ESP32-S3-Touch-LCD-1.28 Rev3. No display library or external sensor.
// QMI8658 register definitions and scaling follow Waveshare's Arduino test demo:
// https://docs.waveshare.com/ESP32-S3-Touch-LCD-1.28/Resources-And-Documents
#include <Arduino.h>
#include <Wire.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLE2902.h>

static const char *SERVICE_ID = "a53a0001-1724-4d9a-9a66-5045fb100002";
static const char *MOTION_ID  = "a53a0002-1724-4d9a-9a66-5045fb100002";
static const char *COMMAND_ID = "a53a0003-1724-4d9a-9a66-5045fb100002";
static BLECharacteristic *motion;
static volatile bool connected = false;
static volatile bool restartAdv = false;

class LinkCallbacks : public BLEServerCallbacks {
  void onConnect(BLEServer *) override {
    connected = true;
    Serial.println("BLE connected");
  }
  void onDisconnect(BLEServer *) override {
    connected = false;
    restartAdv = true;
    Serial.println("BLE disconnected: remote status unavailable");
  }
};

class CommandCallbacks : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic *c) override {
    const std::string msg = c->getValue();
    if (msg.size() != 1) return;
    switch (msg[0]) {
      case 'F': Serial.println("F focus/resume"); break;
      case 'A': Serial.println("A reminder"); break;
      case 'B': Serial.println("B break"); break;
      case 'I': Serial.println("I idle"); break;
    }
  }
};

static uint8_t imu = 0;
static bool readImu(uint8_t reg, uint8_t *out, uint8_t n) {
  Wire.beginTransmission(imu);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(imu, n, (uint8_t)true) != n) return false;
  for (uint8_t i = 0; i < n; ++i) {
    int v = Wire.read();
    if (v < 0) return false;
    out[i] = (uint8_t)v;
  }
  return true;
}

static bool writeImu(uint8_t reg, uint8_t value) {
  Wire.beginTransmission(imu);
  Wire.write(reg);
  Wire.write(value);
  return Wire.endTransmission() == 0;
}

static bool initImu() {
  for (uint8_t addr = 0x6A; addr <= 0x6B; ++addr) {
    imu = addr;
    uint8_t id, enabled;
    if (!readImu(0x00, &id, 1) || id != 0x05) continue;
    if (!writeImu(0x02, 0x60) ||  // CTRL1, register auto-increment
        !writeImu(0x08, 0x00) ||  // disable during setup
        !writeImu(0x03, 0x23) ||  // CTRL2, +/-8g, ODR setting from vendor demo
        !writeImu(0x08, 0x01)) continue; // enable accelerometer only
    delay(30);
    if (readImu(0x08, &enabled, 1) && (enabled & 1)) {
      Serial.printf("QMI8658 0x%02X ready\n", imu);
      return true;
    }
  }
  imu = 0;
  Serial.println("QMI8658 unavailable");
  return false;
}

// Poll at 25 Hz; estimate gravity, count sustained dynamic acceleration.
// Starting thresholds only. Wrist motion is not proof of standing or walking.
static float gravity[3];
static bool seeded = false;
static uint16_t samples = 0, moving = 0;
static bool sampleImu() {
  uint8_t data[6];
  if (!readImu(0x35, data, 6)) return false;
  float energy = 0;
  bool allZero = true, allFF = true;
  for (int i = 0; i < 3; ++i) {
    const int16_t raw = (int16_t)(data[2*i] | (uint16_t(data[2*i+1]) << 8));
    if (raw != 0) allZero = false;
    if (raw != -1) allFF = false;
    float g = raw / 4096.0f;
    if (!seeded) gravity[i] = g;
    gravity[i] += 0.12f * (g - gravity[i]);
    float diff = g - gravity[i];
    energy += diff * diff;
  }
  if (allZero || allFF) return false;
  seeded = true;
  ++samples;
  if (energy > 0.10f * 0.10f) ++moving;
  return true;
}

void setup() {
  Serial.begin(115200);
  Wire.begin(6, 7, 400000);
  Wire.setTimeOut(30);
  initImu();
  BLEDevice::init("FocusBand");
  BLEServer *server = BLEDevice::createServer();
  server->setCallbacks(new LinkCallbacks());
  BLEService *service = server->createService(SERVICE_ID);
  motion = service->createCharacteristic(MOTION_ID,
      BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_NOTIFY);
  motion->addDescriptor(new BLE2902());
  motion->setValue("M,?");
  BLECharacteristic *command = service->createCharacteristic(
      COMMAND_ID, BLECharacteristic::PROPERTY_WRITE);
  command->setCallbacks(new CommandCallbacks());
  service->start();
  BLEAdvertising *adv = BLEDevice::getAdvertising();
  adv->addServiceUUID(SERVICE_ID);
  adv->setScanResponse(true);
  BLEDevice::startAdvertising();
  Serial.println("FocusBand ready");
}

void loop() {
  static uint32_t sampleAt = 0, reportAt = 0, retryAt = 0;
  uint32_t now = millis();
  if (restartAdv) {
    restartAdv = false;
    if (!connected) BLEDevice::startAdvertising();
  }
  if (!imu && now - retryAt >= 3000) {
    retryAt = now;
    initImu();
  }
  if (imu && now - sampleAt >= 40) {
    sampleAt = now;
    if (!sampleImu()) {
      imu = 0;
      retryAt = now;
      seeded = false;
      samples = moving = 0;
    }
  }
  if (now - reportAt >= 1000) {
    reportAt = now;
    const char *msg = (!imu || samples < 15) ? "M,?" :
                      (moving * 5 >= samples ? "M,1" : "M,0");
    motion->setValue(msg);
    if (connected) motion->notify();
    Serial.println(msg);
    samples = moving = 0;
  }
  delay(2);
}
