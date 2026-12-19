// Colour thresholds and the overall air quality assessment.
#pragma once

#include <stdint.h>

#include "state.h"

enum class Level : uint8_t { None, Good, Moderate, Poor, Bad, Severe };

enum class Metric : uint8_t { PM25, CO2, IAQ, Temp, Hum, Pressure, COUNT };

constexpr int METRIC_COUNT = (int)Metric::COUNT;

Level levelPm25(float v);
Level levelPm10(float v);
Level levelCo2(float v);
Level levelIaq(float v);
Level levelTemp(float v);
Level levelHum(float v);
Level levelFor(Metric m, float v);

// A coloured value range used for chart bands. lo/hi may be +-INFINITY.
struct Band {
  float lo, hi;
  Level level;
};

// Returns the number of bands (0 for metrics without thresholds).
int bandsFor(Metric m, const Band** out);

const char* metricName(Metric m);   // "CO₂"
const char* metricUnit(Metric m);   // "ppm"
const char* metricFormat(Metric m); // printf format for the value
float metricValue(const State& s, Metric m);

struct Assessment {
  Level level;
  Metric worst;  // only meaningful when level > Good
  const char* word;
  const char* hint;
};

Assessment assess(const State& s);

// Words of the BSEC IAQ scale ("Excellent" ... "Extreme").
const char* iaqWord(float iaq);
