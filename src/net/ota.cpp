// Firmware updates over WiFi: pio run -e ota -t upload
#include <Arduino.h>
#include <ArduinoOTA.h>

#include "../config.h"
#include "../model/state.h"
#include "../ui/display.h"
#include "../history_store.h"
#include "net.h"

namespace ota {

static bool started = false;

void begin() {
  if (started) return;
  started = true;
  ArduinoOTA.setHostname(DEVICE_HOSTNAME);
  if (strlen(OTA_PASSWORD) > 0) ArduinoOTA.setPassword(OTA_PASSWORD);
  ArduinoOTA.onStart([] {
    historyStore::save();
    g_state.otaActive = true;
    display::otaProgress(0);
  });
  ArduinoOTA.onProgress([](unsigned int done, unsigned int total) {
    static int last = -1;
    int pct = total ? done * 100 / total : 0;
    if (pct != last) {
      last = pct;
      display::otaProgress(pct);
    }
  });
  ArduinoOTA.onEnd([] { display::otaProgress(100); });
  ArduinoOTA.onError([](ota_error_t err) {
    g_state.otaActive = false;
    log_e("OTA error %u", err);
  });
  ArduinoOTA.begin();
}

void loop() {
  if (started) ArduinoOTA.handle();
}

}  // namespace ota
