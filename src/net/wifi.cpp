#include <Arduino.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <WiFi.h>
#include <WiFiManager.h>

#include "../config.h"
#include "../model/state.h"
#include "net.h"

namespace net {

static WiFiManager wm;
static bool servicesUp = false;
static bool portalWasActive = false;
static uint32_t lastStatus = 0;
static bool credsChecked = false;

// The credentials are kept in our own NVS namespace, because WiFiManager in
// non-blocking mode does not reliably persist what the portal receives.
static void loadCreds(String& ssid, String& pass) {
  Preferences p;
  if (!p.begin("wifi", false)) return;
  ssid = p.getString("ssid", "");
  pass = p.getString("pass", "");
  p.end();
}

static void saveCreds(const String& ssid, const String& pass) {
  Preferences p;
  if (!p.begin("wifi", false)) return;
  p.putString("ssid", ssid);
  p.putString("pass", pass);
  p.end();
  log_i("WiFi credentials saved for %s", ssid.c_str());
}

static bool connect(const char* ssid, const char* pass) {
  log_i("Connecting to %s", ssid);
  WiFi.begin(ssid, pass);
  for (int i = 0; i < 150 && WiFi.status() != WL_CONNECTED; i++) delay(100);
  return WiFi.status() == WL_CONNECTED;
}

static void startServices() {
  if (servicesUp) return;
  servicesUp = true;
  configTzTime(TIMEZONE, NTP_SERVER);
  ota::begin();  // also starts mDNS
  MDNS.addService("http", "tcp", cfg::HTTP_PORT);
  metrics::begin();
  log_i("Online: %s (%s.local)", WiFi.localIP().toString().c_str(), DEVICE_HOSTNAME);
}

void begin() {
  State& s = g_state;
  snprintf(s.host, sizeof(s.host), "%s", DEVICE_HOSTNAME);

  WiFi.mode(WIFI_STA);
  WiFi.setHostname(DEVICE_HOSTNAME);
  WiFi.setAutoReconnect(true);

  // Saved credentials first; the ones from secrets.ini are only a default for
  // an unconfigured device.
  String ssid, pass;
  loadCreds(ssid, pass);
  if (ssid.length()) {
    connect(ssid.c_str(), pass.c_str());
  } else if (strlen(WIFI_SSID) > 0) {
    connect(WIFI_SSID, WIFI_PASSWORD);
  }

  wm.setHostname(DEVICE_HOSTNAME);
  wm.setConfigPortalBlocking(false);
  wm.setConfigPortalTimeout(600);
  wm.setConnectTimeout(20);
  wm.setTitle("Air Monitor");
  if (WiFi.status() == WL_CONNECTED || wm.autoConnect(cfg::PORTAL_AP_NAME)) {
    startServices();
  } else {
    log_w("WiFi not connected, setup portal %s started", cfg::PORTAL_AP_NAME);
  }
}

void startPortal() {
  // The portal's web server needs port 80.
  metrics::stop();
  servicesUp = false;
  wm.startConfigPortal(cfg::PORTAL_AP_NAME);
}

void loop(uint32_t now) {
  State& s = g_state;
  wm.process();
  s.portalActive = wm.getConfigPortalActive();
  if (portalWasActive && !s.portalActive) {
    log_i("Setup portal closed");
    WiFi.mode(WIFI_STA);
    if (WiFi.status() != WL_CONNECTED) WiFi.begin();  // retry the stored network
  }
  portalWasActive = s.portalActive;

  bool connected = WiFi.status() == WL_CONNECTED;
  if (connected && !s.portalActive) startServices();

  // Remember the network once a connection works (also after the portal).
  if (connected && !credsChecked) {
    credsChecked = true;
    String ssid, pass;
    loadCreds(ssid, pass);
    if (ssid != WiFi.SSID() || pass != WiFi.psk()) saveCreds(WiFi.SSID(), WiFi.psk());
  }
  if (!connected) credsChecked = false;

  if (now - lastStatus >= 1000) {
    lastStatus = now;
    s.wifiConnected = connected;
    if (connected) {
      s.rssi = WiFi.RSSI();
      snprintf(s.ssid, sizeof(s.ssid), "%s", WiFi.SSID().c_str());
      snprintf(s.ip, sizeof(s.ip), "%s", WiFi.localIP().toString().c_str());
    } else {
      s.ip[0] = 0;
    }
  }

  if (servicesUp) {
    metrics::loop();
    ota::loop();
  }
}

}  // namespace net
