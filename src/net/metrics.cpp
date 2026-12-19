// HTTP server: Prometheus text exposition on /metrics and the dashboard.
#include <Arduino.h>
#include <WebServer.h>
#include <esp_system.h>
#include <math.h>

#include "../config.h"
#include "../model/state.h"
#include "../settings.h"
#include "net.h"

namespace metrics {

static WebServer* server = nullptr;

const char* resetReason() {
  switch (esp_reset_reason()) {
    case ESP_RST_POWERON: return "power-on";
    case ESP_RST_EXT: return "external";
    case ESP_RST_SW: return "software";
    case ESP_RST_PANIC: return "panic";
    case ESP_RST_INT_WDT: return "interrupt-watchdog";
    case ESP_RST_TASK_WDT: return "task-watchdog";
    case ESP_RST_WDT: return "watchdog";
    case ESP_RST_DEEPSLEEP: return "deep-sleep";
    case ESP_RST_BROWNOUT: return "brownout";
    case ESP_RST_SDIO: return "sdio";
    default: return "unknown";
  }
}

static void header(String& out, const char* name, const char* type, const char* help) {
  out += "# HELP ";
  out += name;
  out += ' ';
  out += help;
  out += "\n# TYPE ";
  out += name;
  out += ' ';
  out += type;
  out += '\n';
}

// One sample; NAN values are left out, so a missing sensor shows as absent.
static void sample(String& out, const char* name, const char* labels, float v, int decimals = 2) {
  if (isnan(v)) return;
  out += name;
  if (labels && *labels) {
    out += '{';
    out += labels;
    out += '}';
  }
  char num[24];
  snprintf(num, sizeof(num), " %.*f\n", decimals, v);
  out += num;
}

static bool sensorUp(SensorId id) {
  Health h = g_state.sensor(id).health;
  return h == Health::Ok || h == Health::Calibrating || h == Health::Sleeping;
}

static void handleMetrics() {
  if (!g_settings.metricsOn) {
    server->send(404, "text/plain", "The metrics are disabled in the settings\n");
    return;
  }
  const State& s = g_state;
  String out;
  out.reserve(4096);
  char lbl[48];

  static const char* sizes[] = {"1.0", "2.5", "10"};
  static const char* stds[] = {"cf1", "atm"};
  header(out, "airmon_pm_ug_m3", "gauge", "Particulate matter mass concentration (PMSA003).");
  for (int st = 0; st < 2; st++) {
    for (int i = 0; i < 3; i++) {
      snprintf(lbl, sizeof(lbl), "size=\"%s\",standard=\"%s\"", sizes[i], stds[st]);
      sample(out, "airmon_pm_ug_m3", lbl, s.pm[st][i], 0);
    }
  }

  static const char* counts[] = {"0.3", "0.5", "1.0", "2.5", "5.0", "10"};
  header(out, "airmon_particles_per_dl", "gauge", "Particles larger than size um per 0.1 L of air.");
  for (int i = 0; i < 6; i++) {
    snprintf(lbl, sizeof(lbl), "size=\"%s\"", counts[i]);
    sample(out, "airmon_particles_per_dl", lbl, s.particles[i], 0);
  }

  header(out, "airmon_co2_ppm", "gauge", "CO2 concentration (SCD41).");
  sample(out, "airmon_co2_ppm", nullptr, s.co2, 0);

  header(out, "airmon_temperature_celsius", "gauge", "Temperature per sensor.");
  sample(out, "airmon_temperature_celsius", "sensor=\"scd41\"", s.tempScd);
  sample(out, "airmon_temperature_celsius", "sensor=\"bme688\"", s.tempBme);
  sample(out, "airmon_temperature_celsius", "sensor=\"sht30\"", s.tempSht);

  header(out, "airmon_humidity_percent", "gauge", "Relative humidity per sensor.");
  sample(out, "airmon_humidity_percent", "sensor=\"scd41\"", s.humScd);
  sample(out, "airmon_humidity_percent", "sensor=\"bme688\"", s.humBme);
  sample(out, "airmon_humidity_percent", "sensor=\"sht30\"", s.humSht);

  header(out, "airmon_pressure_pascals", "gauge", "Air pressure (BME688).");
  sample(out, "airmon_pressure_pascals", nullptr, s.pressurePa, 0);
  header(out, "airmon_pressure_sea_level_pascals", "gauge", "Air pressure reduced to sea level.");
  sample(out, "airmon_pressure_sea_level_pascals", nullptr, s.seaLevelPressureHpa() * 100, 0);

  header(out, "airmon_iaq", "gauge", "BSEC indoor air quality index (0-500).");
  sample(out, "airmon_iaq", nullptr, s.iaq, 1);
  header(out, "airmon_iaq_accuracy", "gauge", "BSEC IAQ accuracy (0-3, 3 = calibrated).");
  sample(out, "airmon_iaq_accuracy", nullptr, s.iaqAccuracy < 0 ? NAN : s.iaqAccuracy, 0);
  header(out, "airmon_eco2_ppm", "gauge", "BSEC CO2 equivalent estimated from gas.");
  sample(out, "airmon_eco2_ppm", nullptr, s.eco2, 0);
  header(out, "airmon_voc_ppm", "gauge", "BSEC breath VOC equivalent.");
  sample(out, "airmon_voc_ppm", nullptr, s.voc, 2);

  header(out, "airmon_sensor_up", "gauge", "Whether the sensor delivers data.");
  static const char* ids[] = {"pmsa003", "scd41", "bme688", "sht30"};
  for (int i = 0; i < (int)SensorId::COUNT; i++) {
    snprintf(lbl, sizeof(lbl), "sensor=\"%s\"", ids[i]);
    sample(out, "airmon_sensor_up", lbl, sensorUp((SensorId)i) ? 1 : 0, 0);
  }

  header(out, "airmon_wifi_rssi_dbm", "gauge", "WiFi signal strength.");
  sample(out, "airmon_wifi_rssi_dbm", nullptr, s.rssi, 0);
  header(out, "airmon_heap_free_bytes", "gauge", "Free heap memory.");
  sample(out, "airmon_heap_free_bytes", nullptr, ESP.getFreeHeap(), 0);
  header(out, "airmon_heap_min_free_bytes", "gauge", "Lowest free heap since boot.");
  sample(out, "airmon_heap_min_free_bytes", nullptr, ESP.getMinFreeHeap(), 0);
  header(out, "airmon_uptime_seconds", "counter", "Seconds since boot.");
  sample(out, "airmon_uptime_seconds", nullptr, millis() / 1000.0f, 0);
  header(out, "airmon_build_info", "gauge", "Firmware version.");
  snprintf(lbl, sizeof(lbl), "version=\"%s\"", FW_VERSION);
  sample(out, "airmon_build_info", lbl, 1, 0);
  header(out, "airmon_reset_info", "gauge", "Why the device last started.");
  snprintf(lbl, sizeof(lbl), "reason=\"%s\"", resetReason());
  sample(out, "airmon_reset_info", lbl, 1, 0);

  server->send(200, "text/plain; version=0.0.4; charset=utf-8", out);
  g_state.lastScrapeMs = millis();
  if (g_state.lastScrapeMs == 0) g_state.lastScrapeMs = 1;
  g_state.scrapeCount++;
}

void begin() {
  if (server) return;
  server = new WebServer(cfg::HTTP_PORT);
  server->on("/metrics", HTTP_GET, handleMetrics);
  web::begin(*server);
  server->onNotFound([] { server->send(404, "text/plain", "Not found\n"); });
  server->begin();
}

void stop() {
  if (!server) return;
  server->stop();
  delete server;
  server = nullptr;
}

void loop() {
  if (server) server->handleClient();
  web::loop();
}

}  // namespace metrics
