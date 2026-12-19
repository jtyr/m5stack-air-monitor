#include "display.h"

#include <M5Unified.h>

#include "../model/clock.h"
#include "../model/state.h"
#include "../settings.h"
#include "theme.h"
#include "text.h"
#include "view.h"
#include "widgets.h"

namespace display {

static Canvas canvas(&M5.Display);
static bool ok = false;
static bool dirty = true;
static uint32_t lastDraw = 0;
static uint32_t lastInput = 0;
static uint32_t lastCycle = 0;
static uint8_t appliedBrightness = 0;
static bool asleep = false;
static uint32_t swallowUntil = 0;  // buttons are ignored until then after a wake-up

static constexpr uint32_t WAKE_MS = 30000;         // full brightness after a press at night
static constexpr uint32_t CYCLE_PAUSE_MS = 60000;  // no auto-cycle right after a press

bool isNight() {
  uint8_t a, b;
  struct tm t;
  if (!g_settings.nightWindow(a, b) || !clk::localTime(t)) return false;
  int h = t.tm_hour;
  return a > b ? (h >= a || h < b) : (h >= a && h < b);
}

void applyBrightness() {
  uint8_t pct = g_settings.brightness;
  if (isNight() && millis() - lastInput > WAKE_MS && pct > 10) pct = 10;
  uint8_t v = (uint8_t)(pct * 255 / 100);
  if (v != appliedBrightness) {
    appliedBrightness = v;
    M5.Display.setBrightness(v);
  }
}

bool begin() {
  M5.Display.fillScreen(TFT_BLACK);
  canvas.setColorDepth(lgfx::palette_8bit);
  canvas.setPsram(false);
  ok = canvas.createSprite(w::W, w::H) != nullptr;
  if (!ok) {
    log_e("Cannot allocate the screen buffer");
    return false;
  }
  initPalette(canvas);
  applyBrightness();
  return true;
}

void splash(const char* msg) {
  if (!ok) return;
  canvas.fillScreen(col::Black);
  w::face(canvas, w::W / 2, 80, 30, Level::Good, col::Green);
  txt::draw(canvas, w::W / 2, 145, "Air Monitor", txt::L, col::Text, txt::Center);
  txt::draw(canvas, w::W / 2, 172, msg, txt::S, col::Muted, txt::Center);
  canvas.pushSprite(0, 0);
}

void otaProgress(int pct) {
  if (!ok) return;
  canvas.fillScreen(col::Black);
  txt::draw(canvas, w::W / 2, 95, "Updating firmware", txt::L, col::Text, txt::Center);
  w::levelBar(canvas, 40, 115, w::W - 80, 10, pct / 100.0f, col::Blue);
  char buf[16];
  snprintf(buf, sizeof(buf), "%d %%", pct);
  txt::draw(canvas, w::W / 2, 150, buf, txt::M, col::Muted, txt::Center);
  canvas.pushSprite(0, 0);
}

void requestRedraw() { dirty = true; }

void wake() {
  lastInput = millis();
  lastCycle = lastInput;
  if (!asleep) return;
  asleep = false;
  M5.Display.wakeup();
  appliedBrightness = 0;  // force applyBrightness() to set it again
  applyBrightness();
  dirty = true;
}

bool isAsleep() { return asleep; }

// Milliseconds from t to now. 0 if t is newer, as when wake() ran from a web
// request after the loop took its time stamp.
static uint32_t since(uint32_t now, uint32_t t) { return (int32_t)(now - t) > 0 ? now - t : 0; }

static void sleep() {
  asleep = true;
  M5.Display.sleep();
}

static bool anyButtonPressed() {
  return M5.BtnA.isPressed() || M5.BtnB.isPressed() || M5.BtnC.isPressed();
}

void loop(uint32_t now) {
  M5.update();

  // A press on a dark screen only wakes it up.
  // Its click and hold events come after the release, so keep ignoring the
  // buttons for a moment after that.
  if (asleep && anyButtonPressed()) {
    wake();
    swallowUntil = now + 500;
  }
  if (swallowUntil) {
    if (anyButtonPressed()) swallowUntil = now + 500;
    if ((int32_t)(now - swallowUntil) < 0) return;
    swallowUntil = 0;
  }

  uint16_t timeout = g_settings.screenOffSeconds();
  bool keepOn = g_state.portalActive || g_state.otaActive;
  if (keepOn && asleep) wake();
  if (!asleep && timeout && !keepOn && since(now, lastInput) >= timeout * 1000UL) sleep();
  if (asleep) return;
  ui::Button pressed;
  bool any = true;
  if (M5.BtnA.wasPressed()) {
    pressed = ui::Button::A;
  } else if (M5.BtnC.wasPressed()) {
    pressed = ui::Button::C;
  } else if (M5.BtnB.wasHold()) {
    pressed = ui::Button::HoldB;
  } else if (M5.BtnB.wasClicked()) {
    pressed = ui::Button::B;
  } else {
    any = false;
  }
  if (any) {
    bool wasDimmed = appliedBrightness < g_settings.brightness * 255 / 100;
    lastInput = now;
    lastCycle = now;
    applyBrightness();
    // At night the first press only wakes the screen.
    if (!wasDimmed) ui::handle(pressed, now);
    dirty = true;
  }

  uint16_t cycle = g_settings.autoCycleSeconds();
  if (cycle && ui::g_view.page != ui::Page::Settings && since(now, lastInput) > CYCLE_PAUSE_MS &&
      since(now, lastCycle) >= cycle * 1000UL) {
    lastCycle = now;
    ui::nextPage();
    dirty = true;
  }

  if (g_state.otaActive || !ok) return;
  if (dirty || now - lastDraw >= 1000) {
    applyBrightness();
    ui::render(canvas, now);
    canvas.pushSprite(0, 0);
    lastDraw = now;
    dirty = false;
  }
}

}  // namespace display
