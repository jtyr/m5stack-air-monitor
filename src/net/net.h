// WiFi (with the setup portal), Prometheus endpoint and OTA updates.
#pragma once

#include <stdint.h>

namespace net {
// Connects using stored credentials (or the ones from secrets.ini) and starts
// the setup portal if that fails. Blocks for up to ~20 s.
void begin();
void loop(uint32_t now);
void startPortal();
}  // namespace net

namespace metrics {
void begin();
void stop();
void loop();
}  // namespace metrics

namespace ota {
void begin();
void loop();
}  // namespace ota
