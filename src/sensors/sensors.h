// Sensor drivers. Each driver writes its readings into g_state.
#pragma once

#include <Wire.h>
#include <math.h>
#include <stdint.h>

// Shifts a temperature by an offset in °C and corrects the relative humidity
// for it, keeping the absolute humidity the same.
inline void applyTempOffset(float offset, float& t, float& rh) {
  auto svp = [](float c) { return 6.112f * expf(17.62f * c / (243.12f + c)); };  // Magnus
  float t2 = t + offset;
  rh = rh * svp(t) / svp(t2);
  if (rh > 100) rh = 100;
  if (rh < 0) rh = 0;
  t = t2;
}

namespace pms {
void begin();
void loop(uint32_t now);
void setPeriodic(bool periodic);
}  // namespace pms

namespace scd41 {
bool begin(TwoWire& bus);
void loop(uint32_t now);
void setAsc(bool enabled);
// Forced recalibration to 420 ppm. Blocks for about 1.5 s.
bool calibrate(int16_t& correction);
}  // namespace scd41

namespace bme688 {
bool begin(TwoWire& bus);
void loop(uint32_t now);
}  // namespace bme688

namespace sht30 {
bool begin(TwoWire& bus);
void loop(uint32_t now);
}  // namespace sht30
