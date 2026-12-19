// Web dashboard on / with its JSON data on /api/state and /api/history, and
// the Settings on /api/settings.
#include <Arduino.h>
#include <WebServer.h>
#include <math.h>

#include "../config.h"
#include "../model/history.h"
#include "../model/levels.h"
#include "../model/state.h"
#include "../settings.h"
#include "../ui/display.h"
#include "../ui/view.h"
#include "net.h"

// web/index.html, embedded by board_build.embed_txtfiles.
extern const char indexHtmlStart[] asm("_binary_web_index_html_start");
extern const char indexHtmlEnd[] asm("_binary_web_index_html_end");

namespace web {

static WebServer* server = nullptr;
// Actions that stop the HTTP server run after the response was sent.
static int pendingAction = -1;

static const char* kMetricIds[] = {"pm25", "co2", "iaq", "temp", "hum", "pressure"};

// Small JSON writer; NAN becomes null.
class Json {
 public:
  explicit Json(size_t reserve) { out_.reserve(reserve); }
  String& str() { return out_; }

  void raw(const char* s) { out_ += s; }

  void key(const char* k) {
    sep();
    quoted(k);
    out_ += ':';
    first_ = true;  // a value follows, no comma
  }

  void begin(char c) {
    sep();
    out_ += c;
    first_ = true;
  }

  void end(char c) {
    out_ += c;
    first_ = false;
  }

  void num(float v, int decimals) {
    sep();
    if (isnan(v) || isinf(v)) {
      out_ += "null";
    } else {
      char buf[24];
      snprintf(buf, sizeof(buf), "%.*f", decimals, v);
      out_ += buf;
    }
  }

  void str(const char* s) {
    sep();
    quoted(s);
  }

  void boolean(bool b) {
    sep();
    out_ += b ? "true" : "false";
  }

  void field(const char* k, float v, int decimals) { key(k), num(v, decimals); }
  void field(const char* k, const char* s) { key(k), str(s); }
  void field(const char* k, bool b) { key(k), boolean(b); }

 private:
  void sep() {
    if (!first_) out_ += ',';
    first_ = false;
  }

  void quoted(const char* s) {
    out_ += '"';
    for (; *s; s++) {
      if (*s == '"' || *s == '\\') out_ += '\\';
      if ((uint8_t)*s >= 0x20) out_ += *s;
    }
    out_ += '"';
  }

  String out_;
  bool first_ = true;
};

// Level bands as [low, high, level]; open ends are null.
static void writeBands(Json& j, Metric m) {
  j.key("bands");
  j.begin('[');
  const Band* bands;
  int nb = bandsFor(m, &bands);
  for (int b = 0; b < nb; b++) {
    j.begin('[');
    j.num(bands[b].lo, 1);
    j.num(bands[b].hi, 1);
    j.num((float)bands[b].level, 0);
    j.end(']');
  }
  j.end(']');
}

static float ageSeconds(uint32_t now, uint32_t ms) {
  return ms ? (now - ms) / 1000.0f : NAN;
}

static void handleIndex() {
  server->sendHeader("Cache-Control", "no-cache");
  server->send_P(200, "text/html; charset=utf-8", indexHtmlStart, indexHtmlEnd - indexHtmlStart - 1);
}

static void handleState() {
  const State& s = g_state;
  uint32_t now = millis();
  Json j(2048);
  j.begin('{');
  j.field("version", FW_VERSION);
  j.field("host", s.host);
  j.field("uptime", now / 1000.0f, 0);
  j.field("resetReason", metrics::resetReason());

  Assessment a = assess(s);
  j.key("overall");
  j.begin('{');
  j.field("level", (float)a.level, 0);
  j.field("word", a.word);
  j.field("hint", a.hint);
  j.end('}');

  j.key("metrics");
  j.begin('{');
  for (int i = 0; i < METRIC_COUNT; i++) {
    Metric m = (Metric)i;
    float v = metricValue(s, m);
    j.key(kMetricIds[i]);
    j.begin('{');
    j.field("name", metricName(m));
    j.field("unit", metricUnit(m));
    // The level of the value as shown, so that it matches the scale on the page.
    float shown = m == Metric::Temp ? roundf(v * 10) / 10 : roundf(v);
    j.field("value", shown, m == Metric::Temp ? 1 : 0);
    j.field("level", (float)levelFor(m, shown), 0);
    writeBands(j, m);
    j.end('}');
  }
  j.end('}');

  j.key("pm");
  j.begin('[');
  for (int i = 0; i < 3; i++) j.num(s.pm[(int)PmStd::ATM][i], 0);
  j.end(']');
  j.field("pm10Level", (float)levelPm10(s.pm[(int)PmStd::ATM][2]), 0);
  j.key("particles");
  j.begin('[');
  for (float p : s.particles) j.num(p, 0);
  j.end(']');

  j.key("gas");
  j.begin('{');
  j.field("accuracy", s.iaqAccuracy < 0 ? NAN : (float)s.iaqAccuracy, 0);
  j.field("word", iaqWord(s.iaq));
  j.field("eco2", s.eco2, 0);
  j.field("voc", s.voc, 2);
  j.end('}');

  j.key("climate");
  j.begin('[');
  const struct {
    SensorId id;
    float t, h;
  } climate[] = {{SensorId::SCD41, s.tempScd, s.humScd},
                 {SensorId::BME688, s.tempBme, s.humBme},
                 {SensorId::SHT30, s.tempSht, s.humSht}};
  for (auto& c : climate) {
    j.begin('{');
    j.field("sensor", sensorName(c.id));
    j.field("temp", c.t, 1);
    j.field("hum", c.h, 0);
    j.field("mainTemp", c.id == s.tempSource());
    j.field("mainHum", c.id == s.humSource());
    j.end('}');
  }
  j.end(']');

  j.key("sensors");
  j.begin('[');
  for (int i = 0; i < (int)SensorId::COUNT; i++) {
    const SensorInfo& info = s.sensors[i];
    j.begin('{');
    j.field("name", sensorName((SensorId)i));
    j.field("health", healthName(info.health));
    j.field("ok", info.health == Health::Ok || info.health == Health::Sleeping);
    j.field("age", ageSeconds(now, info.lastUpdateMs), 0);
    j.end('}');
  }
  j.end(']');

  j.key("wifi");
  j.begin('{');
  j.field("ssid", s.ssid);
  j.field("ip", s.ip);
  j.field("rssi", (float)s.rssi, 0);
  j.end('}');
  j.field("scrapeAge", ageSeconds(now, s.lastScrapeMs), 0);
  j.field("heap", (float)ESP.getFreeHeap(), 0);
  j.field("screenOn", !display::isAsleep());
  j.end('}');

  server->sendHeader("Cache-Control", "no-store");
  server->send(200, "application/json", j.str());
}

// 24 h history as 10-minute averages.
static void handleHistory() {
  constexpr int STEP = 10;
  const History& h = g_history;
  int n = h.count();
  Json j(8192);
  j.begin('{');
  j.field("step", (float)STEP * 60, 0);
  j.key("metrics");
  j.begin('{');
  for (int i = 0; i < METRIC_COUNT; i++) {
    Metric m = (Metric)i;
    j.key(kMetricIds[i]);
    j.begin('{');
    j.key("values");
    j.begin('[');
    // Align the buckets to the newest minute.
    for (int start = n % STEP - STEP; start < n; start += STEP) {
      float sum = 0;
      int cnt = 0;
      for (int k = start; k < start + STEP; k++) {
        if (k < 0) continue;
        float v = h.at(m, k);
        if (!isnan(v)) sum += v, cnt++;
      }
      if (start + STEP <= 0) continue;
      j.num(cnt ? sum / cnt : NAN, m == Metric::Temp ? 2 : 1);
    }
    j.end(']');
    j.end('}');
  }
  j.end('}');
  j.end('}');

  server->sendHeader("Cache-Control", "no-store");
  server->send(200, "application/json", j.str());
}

static void sendSettings(const char* msg) {
  Json j(2048);
  j.begin('{');
  if (msg) j.field("message", msg);
  j.key("items");
  j.begin('[');
  char val[40];
  for (int i = 0; i < SETTING_COUNT; i++) {
    SettingItem item = (SettingItem)i;
    settingValue(g_settings, item, val, sizeof(val));
    j.begin('{');
    j.field("id", (float)i, 0);
    j.field("label", settingLabel(item));
    j.field("action", settingIsAction(item));
    if (!settingIsAction(item)) j.field("value", val);
    j.end('}');
  }
  j.end(']');
  j.end('}');
  server->sendHeader("Cache-Control", "no-store");
  server->send(200, "application/json", j.str());
}

static bool itemArg(SettingItem& item) {
  int i = server->arg("item").toInt();
  if (!server->hasArg("item") || i < 0 || i >= SETTING_COUNT) {
    server->send(400, "application/json", "{\"message\":\"Unknown setting\"}");
    return false;
  }
  item = (SettingItem)i;
  return true;
}

static void handleSettings() { sendSettings(nullptr); }

// on=1 turns the screen on like a button press (restarting the screen-off
// timeout), on=0 turns it off.
static void handleScreen() {
  if (server->arg("on") == "0") {
    display::sleep();
  } else {
    display::wake();
  }
  server->sendHeader("Cache-Control", "no-store");
  server->send(200, "application/json", display::isAsleep() ? "{\"screenOn\":false}" : "{\"screenOn\":true}");
}

// item=<index>&dir=<-1|1> moves a value one step, like the buttons do.
static void handleAdjust() {
  SettingItem item;
  if (!itemArg(item)) return;
  int dir = server->arg("dir").toInt() < 0 ? -1 : 1;
  if (!settingIsAction(item) && settingAdjust(g_settings, item, dir)) {
    if (ui::g_hooks.settingChanged) ui::g_hooks.settingChanged(item);
    settingsSave(g_settings);
  }
  sendSettings(g_settings.webOn ? nullptr : "Disabled. Turn it on again on the device.");
}

static void handleAction() {
  SettingItem item;
  if (!itemArg(item)) return;
  if (!settingIsAction(item)) {
    sendSettings(nullptr);
  } else if (item == SettingItem::Co2Calibrate) {
    char msg[64];
    ui::runAction(item, millis(), msg, sizeof(msg));
    sendSettings(msg);
  } else {
    pendingAction = (int)item;
    sendSettings(item == SettingItem::Restart ? "Restarting…" : "WiFi setup started");
  }
}

void loop() {
  if (pendingAction < 0) return;
  SettingItem item = (SettingItem)pendingAction;
  pendingAction = -1;
  delay(200);  // let the response leave
  char msg[64];
  ui::runAction(item, millis(), msg, sizeof(msg));
}

void begin(WebServer& srv) {
  server = &srv;
  // Every route answers 404 while the dashboard is disabled in the settings.
  auto on = [](const char* path, HTTPMethod method, void (*handler)()) {
    server->on(path, method, [handler] {
      if (g_settings.webOn) {
        handler();
      } else {
        server->send(404, "text/plain", "The web dashboard is disabled in the settings\n");
      }
    });
  };
  on("/", HTTP_GET, handleIndex);
  on("/api/state", HTTP_GET, handleState);
  on("/api/history", HTTP_GET, handleHistory);
  on("/api/settings", HTTP_GET, handleSettings);
  on("/api/settings", HTTP_POST, handleAdjust);
  on("/api/settings/action", HTTP_POST, handleAction);
  on("/api/screen", HTTP_POST, handleScreen);
}

}  // namespace web
