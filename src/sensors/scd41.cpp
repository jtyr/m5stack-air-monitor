// SCD41 CO2 sensor (also temperature and humidity, used as the main source).
#include <Arduino.h>
#include <SensirionI2cScd4x.h>
#include <Wire.h>
#include <math.h>

#include "../config.h"
#include "../model/state.h"
#include "../settings.h"
#include "sensors.h"

namespace scd41 {

static SensirionI2cScd4x scd;
static bool present = false;
static uint32_t lastPoll = 0;
static uint32_t lastPressure = 0;
static uint32_t started = 0;

// Saturation vapour pressure (Magnus formula), used to correct humidity
// when the temperature is shifted by the user offset.
static float svp(float t) { return 6.112f * expf(17.62f * t / (243.12f + t)); }

static void start() {
  scd.startPeriodicMeasurement();
  started = millis();
}

static void stop() {
  scd.stopPeriodicMeasurement();
  delay(500);
}

bool begin(TwoWire& bus) {
  SensorInfo& si = g_state.sensor(SensorId::SCD41);
  scd.begin(bus, cfg::SCD41_ADDR);
  scd.wakeUp();
  scd.stopPeriodicMeasurement();
  delay(500);
  scd.reinit();
  delay(30);
  uint64_t serial = 0;
  if (scd.getSerialNumber(serial) != 0) {
    log_w("SCD41 not found");
    si.health = Health::Missing;
    return false;
  }
  present = true;
  scd.setAutomaticSelfCalibrationEnabled(g_settings.co2Asc ? 1 : 0);
  start();
  si.health = Health::Warming;
  log_i("SCD41 serial %llx", serial);
  return true;
}

void setAsc(bool enabled) {
  if (!present) return;
  stop();
  scd.setAutomaticSelfCalibrationEnabled(enabled ? 1 : 0);
  start();
}

bool calibrate(int16_t& correction) {
  if (!present) return false;
  stop();
  uint16_t frc = 0xFFFF;
  int16_t err = scd.performForcedRecalibration(420, frc);
  delay(400);
  start();
  if (err != 0 || frc == 0xFFFF) return false;
  correction = (int16_t)((int32_t)frc - 0x8000);
  return true;
}

void loop(uint32_t now) {
  if (!present || now - lastPoll < 1000) return;
  lastPoll = now;
  State& s = g_state;
  SensorInfo& si = s.sensor(SensorId::SCD41);

  // Pressure compensation from the BME688, once a minute.
  if (!isnan(s.pressurePa) && now - lastPressure > 60000) {
    lastPressure = now;
    uint32_t pa = (uint32_t)s.pressurePa;
    if (pa >= 70000 && pa <= 120000) scd.setAmbientPressure(pa);
  }

  bool ready = false;
  if (scd.getDataReadyStatus(ready) != 0 || !ready) {
    uint32_t since = si.lastUpdateMs ? si.lastUpdateMs : started;
    if (now - since > 30000) si.health = Health::Error;
    return;
  }
  uint16_t co2 = 0;
  float t = NAN, rh = NAN;
  if (scd.readMeasurement(co2, t, rh) != 0 || co2 == 0) return;

  float off = g_settings.tempOffset();
  float t2 = t + off;
  float rh2 = rh * svp(t) / svp(t2);
  if (rh2 > 100) rh2 = 100;
  if (rh2 < 0) rh2 = 0;

  s.co2 = co2;
  s.tempScd = t2;
  s.humScd = rh2;
  si.lastUpdateMs = now;
  si.health = Health::Ok;
}

}  // namespace scd41
