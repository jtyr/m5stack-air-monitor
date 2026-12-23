// BME688 (ENV Pro Unit) with the Bosch BSEC2 library for IAQ, eCO2 and VOC.
//
// The BSEC calibration state is saved to NVS, so that a restart does not
// throw away days of learning.
#include <Arduino.h>
#include <Preferences.h>
#include <Wire.h>
#include <bsec2.h>

#include "../config.h"
#include "../model/state.h"
#include "../settings.h"
#include "sensors.h"

namespace bme688 {

static const uint8_t bsecConfig[] = {
#include "config/bme688/bme688_sel_33v_3s_4d/bsec_selectivity.txt"
};

static constexpr uint32_t STATE_SAVE_MS = 6UL * 3600 * 1000;

static Bsec2 bsec;
static bool present = false;
static uint32_t lastData = 0;
static uint32_t lastSave = 0;
static int8_t savedAccuracy = -1;

static void loadState() {
  Preferences p;
  if (!p.begin("bsec", false)) return;
  uint8_t st[BSEC_MAX_STATE_BLOB_SIZE];
  size_t n = p.isKey("state") ? p.getBytes("state", st, sizeof(st)) : 0;
  p.end();
  if (n == sizeof(st) && bsec.setState(st)) log_i("BSEC state restored");
}

static void saveState() {
  uint8_t st[BSEC_MAX_STATE_BLOB_SIZE];
  if (!bsec.getState(st)) return;
  Preferences p;
  if (!p.begin("bsec", false)) return;
  p.putBytes("state", st, sizeof(st));
  p.end();
  log_i("BSEC state saved");
}

static void onData(const bme68xData data, const bsecOutputs outputs, const Bsec2 b) {
  (void)data;
  (void)b;
  State& s = g_state;
  for (uint8_t i = 0; i < outputs.nOutputs; i++) {
    const bsecData& o = outputs.output[i];
    switch (o.sensor_id) {
      case BSEC_OUTPUT_IAQ:
        s.iaq = o.signal;
        s.iaqAccuracy = o.accuracy;
        break;
      case BSEC_OUTPUT_CO2_EQUIVALENT: s.eco2 = o.signal; break;
      case BSEC_OUTPUT_BREATH_VOC_EQUIVALENT: s.voc = o.signal; break;
      case BSEC_OUTPUT_RAW_PRESSURE: s.pressurePa = o.signal * 100.0f; break;  // hPa -> Pa
      case BSEC_OUTPUT_SENSOR_HEAT_COMPENSATED_TEMPERATURE: s.tempBme = o.signal; break;
      case BSEC_OUTPUT_SENSOR_HEAT_COMPENSATED_HUMIDITY: s.humBme = o.signal; break;
      default: break;
    }
  }
  uint32_t now = millis();
  lastData = now;
  SensorInfo& si = s.sensor(SensorId::BME688);
  si.lastUpdateMs = now;
  si.health = s.iaqAccuracy >= 3 ? Health::Ok : Health::Calibrating;
}

bool begin(TwoWire& bus) {
  SensorInfo& si = g_state.sensor(SensorId::BME688);
  if (!bsec.begin(cfg::BME688_ADDR, bus)) {
    log_w("BME688 not found (BSEC status %d, sensor %d)", bsec.status, bsec.sensor.status);
    si.health = Health::Missing;
    return false;
  }
  if (!bsec.setConfig(bsecConfig)) log_w("BSEC config failed: %d", bsec.status);
  loadState();

  bsecSensor list[] = {
      BSEC_OUTPUT_IAQ,
      BSEC_OUTPUT_CO2_EQUIVALENT,
      BSEC_OUTPUT_BREATH_VOC_EQUIVALENT,
      BSEC_OUTPUT_RAW_PRESSURE,
      BSEC_OUTPUT_SENSOR_HEAT_COMPENSATED_TEMPERATURE,
      BSEC_OUTPUT_SENSOR_HEAT_COMPENSATED_HUMIDITY,
  };
  if (!bsec.updateSubscription(list, sizeof(list) / sizeof(list[0]), BSEC_SAMPLE_RATE_LP)) {
    log_w("BSEC subscription failed: %d", bsec.status);
    si.health = Health::Error;
    return false;
  }
  bsec.attachCallback(onData);
  present = true;
  si.health = Health::Warming;
  lastData = millis();
  lastSave = millis();
  log_i("BSEC %d.%d.%d.%d", bsec.version.major, bsec.version.minor, bsec.version.major_bugfix,
        bsec.version.minor_bugfix);
  return true;
}

void loop(uint32_t now) {
  if (!present) return;
  // BSEC subtracts the heat of the device from the temperature and corrects
  // the humidity (and so the IAQ) with it.
  bsec.setTemperatureOffset(-tenthsToC(g_settings.tempOffsetBme));
  if (!bsec.run()) log_w("BSEC run failed: %d", bsec.status);

  // lastData is set inside run(), so it can be newer than now.
  if ((int32_t)(now - lastData) > 30000) g_state.sensor(SensorId::BME688).health = Health::Error;

  // Save when full accuracy is first reached, then every few hours.
  int8_t acc = g_state.iaqAccuracy;
  if ((acc >= 3 && savedAccuracy < 3) || (acc >= 1 && now - lastSave > STATE_SAVE_MS)) {
    saveState();
    savedAccuracy = acc;
    lastSave = now;
  }
}

}  // namespace bme688
