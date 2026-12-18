// SHT30 in the stand of the kit. It sits inside the stack and reads high,
// which its temperature offset setting corrects.
#include <Arduino.h>
#include <Wire.h>

#include "../config.h"
#include "../model/state.h"
#include "../settings.h"
#include "sensors.h"

namespace sht30 {

static bool present = false;
static TwoWire* wire = &Wire;
static uint32_t lastPoll = 0;

static uint8_t crc8(const uint8_t* d, int n) {
  uint8_t crc = 0xFF;
  for (int i = 0; i < n; i++) {
    crc ^= d[i];
    for (int b = 0; b < 8; b++) crc = (crc & 0x80) ? (crc << 1) ^ 0x31 : crc << 1;
  }
  return crc;
}

bool begin(TwoWire& bus) {
  wire = &bus;
  wire->beginTransmission(cfg::SHT30_ADDR);
  present = wire->endTransmission() == 0;
  g_state.sensor(SensorId::SHT30).health = present ? Health::Warming : Health::Missing;
  if (!present) log_w("SHT30 not found");
  return present;
}

void loop(uint32_t now) {
  if (!present || now - lastPoll < 5000) return;
  lastPoll = now;
  SensorInfo& si = g_state.sensor(SensorId::SHT30);

  // Single shot, high repeatability, no clock stretching.
  wire->beginTransmission(cfg::SHT30_ADDR);
  wire->write(0x24);
  wire->write(0x00);
  if (wire->endTransmission() != 0) {
    si.health = Health::Error;
    return;
  }
  delay(16);
  uint8_t d[6];
  if (wire->requestFrom(cfg::SHT30_ADDR, (uint8_t)6) != 6) {
    si.health = Health::Error;
    return;
  }
  for (auto& b : d) b = wire->read();
  if (crc8(d, 2) != d[2] || crc8(d + 3, 2) != d[5]) return;

  uint16_t rt = (d[0] << 8) | d[1], rh = (d[3] << 8) | d[4];
  float t = -45.0f + 175.0f * rt / 65535.0f, h = 100.0f * rh / 65535.0f;
  applyTempOffset(tenthsToC(g_settings.tempOffsetSht), t, h);
  g_state.tempSht = t;
  g_state.humSht = h;
  si.lastUpdateMs = now;
  si.health = Health::Ok;
}

}  // namespace sht30
