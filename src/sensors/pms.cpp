// PMSA003 particle sensor: reads the 32-byte frames it streams in active mode.
#include <Arduino.h>

#include "../config.h"
#include "../model/state.h"
#include "sensors.h"

namespace pms {

static constexpr uint32_t FRAME_TIMEOUT_MS = 10000;
// Periodic mode: run the fan for WARMUP_MS every PERIOD_MS.
static constexpr uint32_t PERIOD_MS = 5 * 60000;
static constexpr uint32_t WARMUP_MS = 30000;

static uint8_t buf[32];
static uint8_t len = 0;
static bool periodic = false;
static bool awake = true;
static uint32_t wakeAt = 0;
static uint32_t lastFrame = 0;
static bool warnedImplausible = false;

static void setAwake(bool on, uint32_t now) {
  awake = on;
  digitalWrite(cfg::PMS_SET, on ? HIGH : LOW);
  if (on) wakeAt = now;
}

void begin() {
  pinMode(cfg::PMS_SET, OUTPUT);
  setAwake(true, millis());
  Serial2.begin(9600, SERIAL_8N1, cfg::PMS_RX, cfg::PMS_TX);
  g_state.sensor(SensorId::PMSA003).health = Health::Warming;
}

void setPeriodic(bool p) {
  periodic = p;
  if (!p && !awake) setAwake(true, millis());
}

static void parse(uint32_t now) {
  uint16_t sum = 0;
  for (int i = 0; i < 30; i++) sum += buf[i];
  uint16_t check = (buf[30] << 8) | buf[31];
  uint16_t frameLen = (buf[2] << 8) | buf[3];
  if (sum != check || frameLen != 28) return;

  uint16_t d[13];
  for (int i = 0; i < 13; i++) d[i] = (buf[4 + 2 * i] << 8) | buf[5 + 2 * i];

  // In periodic mode ignore the readings while the fan spins up.
  if (periodic && now - wakeAt < WARMUP_MS - 5000) {
    lastFrame = now;
    return;
  }

  State& s = g_state;
  for (int i = 0; i < 3; i++) {
    s.pm[(int)PmStd::CF1][i] = d[i];
    s.pm[(int)PmStd::ATM][i] = d[3 + i];
  }
  for (int i = 0; i < 6; i++) s.particles[i] = d[6 + i];
  lastFrame = now;
  s.sensor(SensorId::PMSA003).lastUpdateMs = now;
  s.sensor(SensorId::PMSA003).health = Health::Ok;

  // Seen on this unit before: PM2.5 high while every count is zero.
  bool allZero = true;
  for (int i = 6; i < 12; i++) allZero &= d[i] == 0;
  if (allZero && d[4] > 50 && !warnedImplausible) {
    warnedImplausible = true;
    log_w("PMSA003: PM2.5=%u but all particle counts are 0, check fan and inlet", d[4]);
  }
}

void loop(uint32_t now) {
  while (Serial2.available()) {
    uint8_t b = Serial2.read();
    if (len == 0 && b != 0x42) continue;
    if (len == 1 && b != 0x4D) {
      len = (b == 0x42) ? 1 : 0;
      continue;
    }
    buf[len++] = b;
    if (len == sizeof(buf)) {
      parse(now);
      len = 0;
    }
  }

  SensorInfo& si = g_state.sensor(SensorId::PMSA003);
  if (periodic) {
    if (awake && now - wakeAt >= WARMUP_MS && lastFrame && now - lastFrame < 3000) {
      setAwake(false, now);
      si.health = Health::Sleeping;
    } else if (!awake && now - wakeAt >= PERIOD_MS) {
      setAwake(true, now);
    }
  }
  if (awake && now - (lastFrame ? lastFrame : wakeAt) > FRAME_TIMEOUT_MS) {
    si.health = Health::Error;
  }
}

}  // namespace pms
