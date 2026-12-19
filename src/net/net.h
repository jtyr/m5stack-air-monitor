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
// Why the device last started, e.g. "power-on", "panic" or "task-watchdog".
const char* resetReason();
void begin();
void stop();
void loop();
}  // namespace metrics

class WebServer;

namespace web {
// Registers the dashboard routes on the metrics HTTP server.
void begin(WebServer& server);
// Runs the actions requested over HTTP once the response was sent.
void loop();
}  // namespace web

namespace ota {
void begin();
void loop();
}  // namespace ota
