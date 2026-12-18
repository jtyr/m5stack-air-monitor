#include "history.h"

#include <math.h>

History g_history;

static constexpr int16_t MISSING = History::MISSING_RAW;

// Fixed-point scale per metric, so that a minute fits into an int16.
static float scaleOf(Metric m) {
  switch (m) {
    case Metric::PM25: return 10;
    case Metric::CO2: return 1;
    case Metric::IAQ: return 10;
    case Metric::Temp: return 100;
    case Metric::Hum: return 100;
    case Metric::Pressure: return 10;  // hPa
    default: return 1;
  }
}

static int16_t encode(Metric m, float v) {
  if (isnan(v)) return MISSING;
  float x = roundf(v * scaleOf(m));
  if (x > 32767) x = 32767;
  if (x < -32767) x = -32767;
  return (int16_t)x;
}

void History::sample(const State& s, uint32_t nowMs) {
  if (!started_) {
    started_ = true;
    periodStart_ = nowMs;
  }
  for (int i = 0; i < METRIC_COUNT; i++) {
    Metric m = (Metric)i;
    if (m == Metric::IAQ && !s.iaqReliable()) continue;
    float v = metricValue(s, m);
    if (isnan(v)) continue;
    sum_[i] += v;
    n_[i]++;
  }
  if (nowMs - periodStart_ < PERIOD_MS) return;
  periodStart_ += PERIOD_MS;
  // After a long stall do not try to catch up minute by minute.
  if (nowMs - periodStart_ >= PERIOD_MS) periodStart_ = nowMs;

  float values[METRIC_COUNT];
  for (int i = 0; i < METRIC_COUNT; i++) {
    values[i] = n_[i] ? sum_[i] / n_[i] : NAN;
    sum_[i] = 0;
    n_[i] = 0;
  }
  push(values);
}

void History::push(const float values[METRIC_COUNT]) {
  int16_t raw[METRIC_COUNT];
  for (int i = 0; i < METRIC_COUNT; i++) raw[i] = encode((Metric)i, values[i]);
  pushRaw(raw);
}

void History::pushRaw(const int16_t values[METRIC_COUNT]) {
  for (int i = 0; i < METRIC_COUNT; i++) data_[i][head_] = values[i];
  head_ = (head_ + 1) % N;
  if (count_ < N) count_++;
  pushes_++;
}

void History::pushGap(uint16_t minutes) {
  int16_t raw[METRIC_COUNT];
  for (int i = 0; i < METRIC_COUNT; i++) raw[i] = MISSING;
  if (minutes > N) minutes = N;
  while (minutes--) pushRaw(raw);
}

int16_t History::rawAt(Metric m, uint16_t i) const {
  if (i >= count_) return MISSING;
  return data_[(int)m][(head_ + N - count_ + i) % N];
}

float History::at(Metric m, uint16_t i) const {
  int16_t raw = rawAt(m, i);
  if (raw == MISSING) return NAN;
  return raw / scaleOf(m);
}

History::Stats History::stats(Metric m) const {
  Stats st{INFINITY, 0, -INFINITY, false};
  double sum = 0;
  uint32_t n = 0;
  for (uint16_t i = 0; i < count_; i++) {
    float v = at(m, i);
    if (isnan(v)) continue;
    if (v < st.min) st.min = v;
    if (v > st.max) st.max = v;
    sum += v;
    n++;
  }
  if (n) {
    st.avg = sum / n;
    st.valid = true;
  }
  return st;
}
