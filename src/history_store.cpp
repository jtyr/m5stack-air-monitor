#include "history_store.h"

#include <Arduino.h>
#include <LittleFS.h>
#include <time.h>

#include "model/history.h"

namespace historyStore {

static const char* PATH = "/history.bin";
static constexpr uint32_t MAGIC = 0x31484d41;  // "AMH1"
static constexpr uint32_t SAVE_EVERY = 10;     // minutes
static constexpr uint32_t SYNC_WAIT_MS = 120000;

struct Header {
  uint32_t magic;
  uint16_t metrics;
  uint16_t count;
  uint32_t newest;  // Unix time of the newest minute, 0 if unknown
};

static bool mounted = false;
static bool isPending = false;
static uint32_t savedPushes = 0;

static uint32_t unixTime() {
  time_t t = time(nullptr);
  return t >= 1700000000 ? (uint32_t)t : 0;
}

void begin() {
  mounted = LittleFS.begin(true);
  if (!mounted) {
    log_e("Cannot mount the file system, the history is not kept");
    return;
  }
  isPending = LittleFS.exists(PATH);
}

bool pending() { return isPending; }

static void restore() {
  isPending = false;
  File f = LittleFS.open(PATH, "r");
  if (!f) return;
  Header h;
  if (f.read((uint8_t*)&h, sizeof(h)) != sizeof(h) || h.magic != MAGIC || h.metrics != METRIC_COUNT ||
      h.count > History::N || f.size() != sizeof(h) + h.count * METRIC_COUNT * sizeof(int16_t)) {
    log_w("Ignoring an invalid saved history");
    return;
  }
  uint32_t now = unixTime();
  uint32_t gap = 0;
  if (now && h.newest) {
    if (now < h.newest) return;
    gap = (now - h.newest) / 60;
    if (gap >= History::N) {
      Serial.println("Saved history is older than 24 h, dropped");
      return;
    }
  }
  int16_t row[METRIC_COUNT];
  for (uint16_t i = 0; i < h.count; i++) {
    if (f.read((uint8_t*)row, sizeof(row)) != sizeof(row)) break;
    g_history.pushRaw(row);
  }
  g_history.pushGap(gap);
  savedPushes = g_history.pushes();
  Serial.printf("Restored %u minutes of history (%lu min gap)\n", h.count, (unsigned long)gap);
}

void save() {
  if (!mounted || isPending) return;
  File f = LittleFS.open(PATH, "w");
  if (!f) return;
  Header h{MAGIC, METRIC_COUNT, g_history.count(), unixTime()};
  f.write((const uint8_t*)&h, sizeof(h));
  int16_t row[METRIC_COUNT];
  for (uint16_t i = 0; i < h.count; i++) {
    for (int m = 0; m < METRIC_COUNT; m++) row[m] = g_history.rawAt((Metric)m, i);
    f.write((const uint8_t*)row, sizeof(row));
  }
  f.close();
  savedPushes = g_history.pushes();
}

void loop(uint32_t now) {
  if (isPending) {
    if (unixTime() || now > SYNC_WAIT_MS) restore();
    return;
  }
  if (g_history.pushes() - savedPushes >= SAVE_EVERY) save();
}

}  // namespace historyStore
