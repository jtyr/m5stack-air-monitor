// Sensor drivers. Each driver writes its readings into g_state.
#pragma once

#include <Wire.h>
#include <stdint.h>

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
