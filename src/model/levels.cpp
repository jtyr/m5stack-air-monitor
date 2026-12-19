#include "levels.h"

#include <math.h>

Level levelPm25(float v) {
  if (isnan(v)) return Level::None;
  if (v <= 9) return Level::Good;
  if (v <= 35) return Level::Moderate;
  if (v <= 55) return Level::Poor;
  if (v <= 125) return Level::Bad;
  return Level::Severe;
}

Level levelPm10(float v) {
  if (isnan(v)) return Level::None;
  if (v <= 54) return Level::Good;
  if (v <= 154) return Level::Moderate;
  if (v <= 254) return Level::Poor;
  if (v <= 354) return Level::Bad;
  return Level::Severe;
}

Level levelCo2(float v) {
  if (isnan(v)) return Level::None;
  if (v < 800) return Level::Good;
  if (v < 1000) return Level::Moderate;
  if (v < 1500) return Level::Poor;
  if (v < 2000) return Level::Bad;
  return Level::Severe;
}

Level levelIaq(float v) {
  if (isnan(v)) return Level::None;
  if (v <= 50) return Level::Good;
  if (v <= 100) return Level::Moderate;
  if (v <= 150) return Level::Poor;
  if (v <= 200) return Level::Bad;
  return Level::Severe;
}

Level levelTemp(float v) {
  if (isnan(v)) return Level::None;
  if (v >= 19 && v <= 24) return Level::Good;
  if (v >= 17 && v <= 26) return Level::Moderate;
  return Level::Bad;
}

Level levelHum(float v) {
  if (isnan(v)) return Level::None;
  if (v >= 40 && v <= 60) return Level::Good;
  if (v >= 30 && v <= 70) return Level::Moderate;
  return Level::Bad;
}

Level levelFor(Metric m, float v) {
  switch (m) {
    case Metric::PM25: return levelPm25(v);
    case Metric::CO2: return levelCo2(v);
    case Metric::IAQ: return levelIaq(v);
    case Metric::Temp: return levelTemp(v);
    case Metric::Hum: return levelHum(v);
    default: return Level::None;
  }
}

static const Band kPm25[] = {
    {-INFINITY, 9, Level::Good}, {9, 35, Level::Moderate}, {35, 55, Level::Poor},
    {55, 125, Level::Bad}, {125, INFINITY, Level::Severe}};
static const Band kCo2[] = {
    {-INFINITY, 800, Level::Good}, {800, 1000, Level::Moderate}, {1000, 1500, Level::Poor},
    {1500, 2000, Level::Bad}, {2000, INFINITY, Level::Severe}};
static const Band kIaq[] = {
    {-INFINITY, 50, Level::Good}, {50, 100, Level::Moderate}, {100, 150, Level::Poor},
    {150, 200, Level::Bad}, {200, INFINITY, Level::Severe}};
static const Band kTemp[] = {
    {-INFINITY, 17, Level::Bad}, {17, 19, Level::Moderate}, {19, 24, Level::Good},
    {24, 26, Level::Moderate}, {26, INFINITY, Level::Bad}};
// Not an air quality level: low and high pressure only show the weather.
static const Band kPressure[] = {
    {-INFINITY, 1000, Level::Moderate}, {1000, 1025, Level::Good}, {1025, INFINITY, Level::Moderate}};
static const Band kHum[] = {
    {-INFINITY, 30, Level::Bad}, {30, 40, Level::Moderate}, {40, 60, Level::Good},
    {60, 70, Level::Moderate}, {70, INFINITY, Level::Bad}};

int bandsFor(Metric m, const Band** out) {
  switch (m) {
    case Metric::PM25: *out = kPm25; return 5;
    case Metric::CO2: *out = kCo2; return 5;
    case Metric::IAQ: *out = kIaq; return 5;
    case Metric::Temp: *out = kTemp; return 5;
    case Metric::Hum: *out = kHum; return 5;
    case Metric::Pressure: *out = kPressure; return 3;
    default: *out = nullptr; return 0;
  }
}

const char* metricName(Metric m) {
  switch (m) {
    case Metric::PM25: return "PM2.5";
    case Metric::CO2: return "CO₂";
    case Metric::IAQ: return "Gas IAQ";
    case Metric::Temp: return "Temperature";
    case Metric::Hum: return "Humidity";
    case Metric::Pressure: return "Pressure";
    default: return "?";
  }
}

const char* metricUnit(Metric m) {
  switch (m) {
    case Metric::PM25: return "µg/m³";
    case Metric::CO2: return "ppm";
    case Metric::IAQ: return "/500";
    case Metric::Temp: return "°C";
    case Metric::Hum: return "%";
    case Metric::Pressure: return "hPa";
    default: return "";
  }
}

const char* metricFormat(Metric m) {
  return m == Metric::Temp ? "%.1f" : "%.0f";
}

float metricValue(const State& s, Metric m) {
  switch (m) {
    case Metric::PM25: return s.pm[(int)PmStd::ATM][1];
    case Metric::CO2: return s.co2;
    case Metric::IAQ: return s.iaq;
    case Metric::Temp: return s.temperature();
    case Metric::Hum: return s.humidity();
    case Metric::Pressure: return s.seaLevelPressureHpa();
    default: return NAN;
  }
}

static const char* hintFor(Metric m, Level l, float v) {
  bool high = l >= Level::Poor;
  switch (m) {
    case Metric::CO2:
      return high ? "CO₂ is high. Open a window." : "CO₂ is rising. Air the room soon.";
    case Metric::PM25:
      return high ? "Many particles. Filter the air." : "Some particles in the air.";
    case Metric::IAQ:
      return high ? "VOCs are high. Ventilate." : "Some VOCs. Air the room.";
    case Metric::Temp:
      if (v > 24) return l == Level::Moderate ? "It is a bit warm." : "It is too warm.";
      return l == Level::Moderate ? "It is a bit cool." : "It is too cold.";
    case Metric::Hum:
      if (v > 60) return l == Level::Moderate ? "Air is a bit humid." : "Air is too humid. Ventilate.";
      return l == Level::Moderate ? "Air is a bit dry." : "Air is very dry.";
    default:
      return "";
  }
}

static const char* wordFor(Level l) {
  switch (l) {
    case Level::Good: return "GOOD";
    case Level::Moderate: return "MODERATE";
    case Level::Poor: return "POOR";
    case Level::Bad: return "BAD";
    case Level::Severe: return "HAZARDOUS";
    default: return "WAITING";
  }
}

Assessment assess(const State& s) {
  // Order decides ties: the first metric with the worst level wins.
  static const Metric order[] = {Metric::CO2, Metric::PM25, Metric::IAQ, Metric::Hum, Metric::Temp};
  Assessment a{Level::None, Metric::CO2, nullptr, nullptr};
  float worstValue = NAN;
  for (Metric m : order) {
    if (m == Metric::IAQ && !s.iaqReliable()) continue;
    float v = metricValue(s, m);
    Level l = levelFor(m, v);
    if (l > a.level) {
      a.level = l;
      a.worst = m;
      worstValue = v;
    }
  }
  a.word = wordFor(a.level);
  if (a.level == Level::None) {
    a.hint = "Sensors are warming up.";
  } else if (a.level == Level::Good) {
    a.hint = "Everything looks good.";
  } else {
    a.hint = hintFor(a.worst, a.level, worstValue);
  }
  return a;
}

const char* iaqWord(float iaq) {
  if (isnan(iaq)) return "";
  if (iaq <= 50) return "Excellent";
  if (iaq <= 100) return "Good";
  if (iaq <= 150) return "Light";
  if (iaq <= 200) return "Moderate";
  if (iaq <= 250) return "Heavy";
  if (iaq <= 350) return "Severe";
  return "Extreme";
}
