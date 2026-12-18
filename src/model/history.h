// 24 hours of one-minute averages per metric, kept in RAM.
#pragma once

#include <stdint.h>

#include "levels.h"
#include "state.h"

class History {
 public:
  static constexpr uint16_t N = 1440;  // 24 h at one sample per minute
  static constexpr uint32_t PERIOD_MS = 60000;

  // Feed the current readings (call every few seconds).
  void sample(const State& s, uint32_t nowMs);

  // Number of stored minutes (0..N).
  uint16_t count() const { return count_; }

  // i = 0 is the oldest stored minute, count()-1 the newest. NAN if missing.
  float at(Metric m, uint16_t i) const;

  struct Stats {
    float min, avg, max;
    bool valid;
  };
  Stats stats(Metric m) const;

  // Directly append one minute (used by the simulator).
  void push(const float values[METRIC_COUNT]);

 private:
  int16_t data_[METRIC_COUNT][N];
  uint16_t head_ = 0;  // next write position
  uint16_t count_ = 0;
  float sum_[METRIC_COUNT] = {};
  uint16_t n_[METRIC_COUNT] = {};
  uint32_t periodStart_ = 0;
  bool started_ = false;
};

extern History g_history;
