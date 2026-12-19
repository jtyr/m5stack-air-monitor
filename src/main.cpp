// M5Stack Air Monitor: setup and the cooperative main loop.
#include <Arduino.h>
#include <M5Unified.h>
#include <Wire.h>

#include "config.h"
#include "model/clock.h"
#include "model/history.h"
#include "model/state.h"
#include "net/net.h"
#include "sensors/sensors.h"
#include "history_store.h"
#include "settings.h"
#include "ui/display.h"
#include "ui/view.h"

uint32_t clk::ms() { return millis(); }

bool clk::localTime(struct tm& out) {
  time_t now = time(nullptr);
  if (now < 1700000000) return false;  // not synced yet
  localtime_r(&now, &out);
  return true;
}

// --- Hooks called from the Settings screen ---------------------------------

static void onSettingChanged(SettingItem item) {
  switch (item) {
    case SettingItem::Brightness:
    case SettingItem::NightDim:
      display::applyBrightness();
      break;
    case SettingItem::Co2Asc:
      scd41::setAsc(g_settings.co2Asc);
      break;
    case SettingItem::PmMode:
      pms::setPeriodic(g_settings.pmMode == 1);
      break;
    default:
      break;
  }
}

static void onSettingsClosed() { settingsSave(g_settings); }

static bool onCalibrateCo2(int16_t& correction) {
  display::splash("Calibrating CO₂…");
  return scd41::calibrate(correction);
}

static void onRestart() {
  historyStore::save();
  settingsSave(g_settings);
  delay(300);
  ESP.restart();
}

// --- I2C buses ----------------------------------------------------------------

static bool probe(TwoWire& bus, uint8_t addr) {
  bus.beginTransmission(addr);
  return bus.endTransmission() == 0;
}

// Lists what answers on a bus, to help with wiring problems.
static void scanBus(TwoWire& bus, const char* name) {
  Serial.printf("I2C %s:", name);
  for (uint8_t addr = 1; addr < 127; addr++)
    if (probe(bus, addr)) Serial.printf(" 0x%02x", addr);
  Serial.println();
}

// --- CO2 alert beep ---------------------------------------------------------

static void co2Alert(uint32_t now) {
  static bool armed = true;
  static uint8_t beeps = 0;
  static uint32_t nextBeep = 0;
  uint16_t limit = g_settings.co2AlertPpm();
  float co2 = g_state.co2;

  if (!limit || isnan(co2)) {
    armed = true;
  } else if (armed && co2 > limit) {
    armed = false;
    if (!display::isNight()) {
      display::wake();
      beeps = 3;
      nextBeep = now;
    }
  } else if (!armed && co2 < limit - 100) {
    armed = true;  // re-arm with hysteresis
  }

  if (beeps && (int32_t)(now - nextBeep) >= 0) {
    M5.Speaker.tone(2000, 150);
    beeps--;
    nextBeep = now + 300;
  }
}

// ----------------------------------------------------------------------------

void setup() {
  auto mcfg = M5.config();
  mcfg.serial_baudrate = 115200;
  mcfg.internal_imu = false;
  M5.begin(mcfg);
  M5.BtnB.setHoldThresh(800);
  M5.Speaker.setVolume(80);

  settingsLoad(g_settings);
  historyStore::begin();
  display::begin();  // allocate the screen buffer before WiFi
  display::splash("Starting sensors…");
  log_i("Air Monitor %s", FW_VERSION);

  // Port A shares G21/G22 with the internal bus; drive it with Wire.
  M5.In_I2C.release();
  Wire.begin(cfg::I2C_SDA, cfg::I2C_SCL, cfg::I2C_FREQ);

  scanBus(Wire, "Port A (G21/G22)");

  pms::begin();
  pms::setPeriodic(g_settings.pmMode == 1);
  scd41::begin(Wire);
  bme688::begin(Wire);
  sht30::begin(Wire);

  ui::g_hooks.settingChanged = onSettingChanged;
  ui::g_hooks.settingsClosed = onSettingsClosed;
  ui::g_hooks.calibrateCo2 = onCalibrateCo2;
  ui::g_hooks.startWifiSetup = net::startPortal;
  ui::g_hooks.restart = onRestart;

  display::splash("Connecting to WiFi…");
  net::begin();
}

void loop() {
  uint32_t now = millis();

  pms::loop(now);
  scd41::loop(now);
  bme688::loop(now);
  sht30::loop(now);

  // Readings older than STALE_MS are cleared so that nothing frozen is shown.
  static uint32_t lastHousekeeping = 0;
  if (now - lastHousekeeping >= 5000) {
    lastHousekeeping = now;
    State& s = g_state;
    auto stale = [&](SensorId id) {
      const SensorInfo& si = s.sensor(id);
      return si.lastUpdateMs && now - si.lastUpdateMs > cfg::STALE_MS &&
             si.health != Health::Sleeping;
    };
    if (stale(SensorId::SCD41)) s.co2 = s.tempScd = s.humScd = NAN;
    if (stale(SensorId::SHT30)) s.tempSht = s.humSht = NAN;
    if (stale(SensorId::BME688)) {
      s.tempBme = s.humBme = s.pressurePa = s.iaq = s.eco2 = s.voc = NAN;
      s.iaqAccuracy = -1;
    }
    if (stale(SensorId::PMSA003)) {
      for (auto& row : s.pm)
        for (auto& v : row) v = NAN;
      for (auto& v : s.particles) v = NAN;
    }
    s.heapFree = ESP.getFreeHeap();
    s.heapMinFree = ESP.getMinFreeHeap();
    if (!historyStore::pending()) g_history.sample(s, now);
  }

  // Readings summary on the serial log.
  static uint32_t lastLog = 0;
  if (now - lastLog >= 10000) {
    lastLog = now;
    const State& s = g_state;
    Serial.printf("[%lus] PMSA003 %s: PM1/2.5/10 atm=%.0f/%.0f/%.0f counts=%.0f/%.0f/%.0f/%.0f/%.0f/%.0f\n",
                  (unsigned long)(now / 1000), healthName(s.sensor(SensorId::PMSA003).health),
                  s.pm[1][0], s.pm[1][1], s.pm[1][2], s.particles[0], s.particles[1],
                  s.particles[2], s.particles[3], s.particles[4], s.particles[5]);
    Serial.flush();
    Serial.printf("  SCD41 %s: CO2=%.0f T=%.1f RH=%.0f\n",
                  healthName(s.sensor(SensorId::SCD41).health), s.co2, s.tempScd, s.humScd);
    Serial.flush();
    Serial.printf("  BME688 %s: IAQ=%.0f acc=%d P=%.0f T=%.1f RH=%.0f\n",
                  healthName(s.sensor(SensorId::BME688).health), s.iaq, s.iaqAccuracy,
                  s.pressurePa, s.tempBme, s.humBme);
    Serial.flush();
    Serial.printf("  SHT30 %s: T=%.1f RH=%.0f | heap=%lu\n",
                  healthName(s.sensor(SensorId::SHT30).health), s.tempSht, s.humSht,
                  (unsigned long)ESP.getFreeHeap());
    Serial.flush();
    Serial.printf("  WiFi %s ip=%s rssi=%d\n", s.wifiConnected ? "up" : "down", s.ip, s.rssi);
    Serial.flush();
  }

  co2Alert(now);
  net::loop(now);
  historyStore::loop(now);
  display::loop(now);
  delay(5);
}
