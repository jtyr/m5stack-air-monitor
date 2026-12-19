// NVS persistence of the settings (device only).
#ifdef ARDUINO

#include <Preferences.h>

#include <initializer_list>

#include "settings.h"

static const char* NS = "settings";

void settingsLoad(Settings& s) {
  Preferences p;
  if (!p.begin(NS, false)) return;  // read-write, so a missing namespace is no error
  Settings d;
  s.brightness = p.getUChar("bright", d.brightness);
  s.nightDim = p.getUChar("night", d.nightDim);
  s.screenOff = p.getUChar("scroff", d.screenOff);
  s.autoCycle = p.getUChar("cycle", d.autoCycle);
  s.tempOffsetScd = p.getChar("toff", d.tempOffsetScd);
  s.tempOffsetBme = p.getChar("toffbme", d.tempOffsetBme);
  s.tempOffsetSht = p.getChar("toffsht", d.tempOffsetSht);
  s.altitude = p.getUShort("alt", d.altitude);
  s.co2Asc = p.getBool("asc", d.co2Asc);
  s.pmMode = p.getUChar("pmmode", d.pmMode);
  s.co2Alert = p.getUChar("alert", d.co2Alert);
  s.metricsOn = p.getBool("metrics", d.metricsOn);
  s.webOn = p.getBool("web", d.webOn);
  p.end();
  if (s.brightness < 10 || s.brightness > 100) s.brightness = d.brightness;
  if (s.altitude > 3000) s.altitude = d.altitude;
  for (int8_t* t : {&s.tempOffsetScd, &s.tempOffsetBme, &s.tempOffsetSht}) {
    if (*t < -50 || *t > 50) *t = 0;
  }
}

void settingsSave(const Settings& s) {
  Preferences p;
  if (!p.begin(NS, false)) return;
  p.putUChar("bright", s.brightness);
  p.putUChar("night", s.nightDim);
  p.putUChar("scroff", s.screenOff);
  p.putUChar("cycle", s.autoCycle);
  p.putChar("toff", s.tempOffsetScd);
  p.putChar("toffbme", s.tempOffsetBme);
  p.putChar("toffsht", s.tempOffsetSht);
  p.putUShort("alt", s.altitude);
  p.putBool("asc", s.co2Asc);
  p.putUChar("pmmode", s.pmMode);
  p.putUChar("alert", s.co2Alert);
  p.putBool("metrics", s.metricsOn);
  p.putBool("web", s.webOn);
  p.end();
}

#endif
