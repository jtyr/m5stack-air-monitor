// Native simulator: renders every screen with sample data into PNG files.
//
//   pio run -e sim && .pio/build/sim/program [output-dir]
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>

#include <string>
#include <vector>

#include "../src/model/clock.h"
#include "../src/model/history.h"
#include "../src/model/state.h"
#include "../src/settings.h"
#include "../src/ui/theme.h"
#include "../src/ui/view.h"

static uint32_t g_now = (3 * 86400 + 4 * 3600 + 12 * 60) * 1000u;

uint32_t clk::ms() { return g_now; }

// Fixed clock so the screenshots don't change between runs.
bool clk::localTime(struct tm& out) {
  out = {};
  out.tm_year = 2026 - 1900;
  out.tm_mon = 0;
  out.tm_mday = 15;
  out.tm_hour = 14;
  out.tm_min = 32;
  out.tm_wday = 4;
  return true;
}

void settingsLoad(Settings&) {}
void settingsSave(const Settings&) {}

static void put32(std::vector<uint8_t>& v, uint32_t x) {
  for (int i = 3; i >= 0; i--) v.push_back((x >> (i * 8)) & 0xff);
}

static void chunk(FILE* f, const char* type, const std::vector<uint8_t>& data) {
  std::vector<uint8_t> buf;
  put32(buf, data.size());
  buf.insert(buf.end(), type, type + 4);
  buf.insert(buf.end(), data.begin(), data.end());
  uint32_t crc = crc32(0, buf.data() + 4, buf.size() - 4);
  put32(buf, crc);
  fwrite(buf.data(), 1, buf.size(), f);
}

static void writePng(Canvas& c, const std::string& path) {
  int w = c.width(), h = c.height();
  const uint8_t* px = (const uint8_t*)c.getBuffer();
  std::vector<uint8_t> raw;
  for (int y = 0; y < h; y++) {
    raw.push_back(0);
    for (int x = 0; x < w; x++) {
      uint32_t rgb = kPaletteRgb[px[y * w + x] % col::COUNT];
      raw.push_back(rgb >> 16);
      raw.push_back(rgb >> 8);
      raw.push_back(rgb);
    }
  }
  uLongf zlen = compressBound(raw.size());
  std::vector<uint8_t> z(zlen);
  compress(z.data(), &zlen, raw.data(), raw.size());
  z.resize(zlen);
  FILE* f = fopen(path.c_str(), "wb");
  if (!f) return;
  const uint8_t sig[] = {0x89, 'P', 'N', 'G', 0x0d, 0x0a, 0x1a, 0x0a};
  fwrite(sig, 1, 8, f);
  std::vector<uint8_t> ihdr;
  put32(ihdr, w);
  put32(ihdr, h);
  ihdr.insert(ihdr.end(), {8, 2, 0, 0, 0});
  chunk(f, "IHDR", ihdr);
  chunk(f, "IDAT", z);
  chunk(f, "IEND", {});
  fclose(f);
  printf("wrote %s\n", path.c_str());
}

static void sampleData() {
  State& s = g_state;
  float cf1[3] = {6, 10, 64}, atm[3] = {5, 8, 61};
  if (getenv("SIM_PM")) atm[1] = atof(getenv("SIM_PM"));
  float counts[6] = {1520, 430, 96, 12, 3, 1};
  memcpy(s.pm[0], cf1, sizeof(cf1));
  memcpy(s.pm[1], atm, sizeof(atm));
  memcpy(s.particles, counts, sizeof(counts));
  s.co2 = 1120;
  s.tempScd = 22.4;
  s.humScd = 34;
  s.tempBme = 22.1;
  s.humBme = 35;
  s.pressurePa = 101320;
  s.iaq = 74;
  s.iaqAccuracy = 2;
  s.eco2 = 690;
  s.voc = 0.9;
  s.tempSht = 27.8;
  s.humSht = 26;
  for (auto& si : s.sensors) si.health = Health::Ok;
  s.sensor(SensorId::BME688).health = Health::Calibrating;
  s.wifiConnected = true;
  s.rssi = -58;
  strcpy(s.ssid, "HomeNet");
  strcpy(s.ip, "192.168.1.42");
  strcpy(s.host, "air-monitor");
  s.lastScrapeMs = g_now - 12000;
  s.heapFree = 142 * 1024;
  s.heapMinFree = 118 * 1024;

  // 24 h of history: CO2 rising in the evening and during the day.
  for (int i = 0; i < History::N; i++) {
    float t = i / 60.0f;  // hours since start
    float co2 = 520 + 300 * expf(-powf((t - 6) / 1.5f, 2)) + 450 * expf(-powf((t - 13) / 2.5f, 2)) +
                550 * expf(-powf((t - 23) / 3.0f, 2)) + 20 * sinf(i * 0.7f);
    float v[METRIC_COUNT] = {
        6 + 4 * sinf(t / 3) + (t > 20 ? 6 : 0),
        co2,
        60 + 25 * sinf(t / 4),
        21.5f + 1.2f * sinf((t - 6) / 3.8f),
        38 + 5 * sinf(t / 5),
        1012 + 2 * sinf(t / 7),
    };
    if (i < 200) {
      for (float& x : v) x = NAN;  // device started 20 h ago
    }
    g_history.push(v);
  }
}

int main(int argc, char** argv) {
  std::string dir = argc > 1 ? argv[1] : ".";
  Canvas c;
  c.setColorDepth(lgfx::palette_8bit);
  if (!c.createSprite(320, 240)) {
    fprintf(stderr, "cannot create sprite\n");
    return 1;
  }
  initPalette(c);
  sampleData();
  g_settings.tempOffsetTenths = -15;

  struct Shot {
    const char* name;
    ui::Page page;
  } shots[] = {{"1-overview", ui::Page::Overview},   {"2-particulates", ui::Page::Particulates},
               {"3-gas-climate", ui::Page::GasClimate}, {"4-trends", ui::Page::Trends},
               {"5-system", ui::Page::System},       {"6-settings", ui::Page::Settings}};
  for (auto& s : shots) {
    ui::g_view.page = s.page;
    if (s.page == ui::Page::Settings) {
      ui::g_view.sel = 3;
      ui::g_view.editing = true;
    }
    ui::render(c, g_now);
    writePng(c, dir + "/" + s.name + ".png");
  }

  // Extra states for checking the layout: waiting for data, good air, WiFi
  // setup, toast.
  if (!getenv("SIM_EXTRA")) return 0;
  ui::g_view = ui::View();
  State fresh;
  g_state = fresh;
  ui::render(c, g_now);
  writePng(c, dir + "/7-waiting.png");

  sampleData();
  g_state.co2 = 640;
  g_state.humScd = 45;
  ui::render(c, g_now);
  writePng(c, dir + "/8-good.png");

  g_state.wifiConnected = false;
  g_state.portalActive = true;
  ui::render(c, g_now);
  writePng(c, dir + "/9-portal.png");

  g_state.portalActive = false;
  ui::g_view.trend = Metric::Temp;
  ui::g_view.page = ui::Page::Trends;
  ui::showToast("CO₂ calibrated (−23 ppm)", g_now);
  ui::render(c, g_now);
  writePng(c, dir + "/10-trends-temp-toast.png");
  return 0;
}
