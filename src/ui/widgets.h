// Shared building blocks of the screens. Layout constants are in real pixels
// (the mockups are drawn at 2x).
#pragma once

#include <stddef.h>

#include "text.h"

namespace w {

constexpr int W = 320;
constexpr int H = 240;
constexpr int TOP = 20;   // height of the status bar
constexpr int BOT = 222;  // y of the bottom bar
constexpr int MX = 7;     // side margin
constexpr int GAP = 6;    // gap between tiles
constexpr int CW = W - 2 * MX;  // content width

// Status bar. title == nullptr shows the clock instead. page < 0 hides the dots.
// right == nullptr shows the WiFi icon and the age of the last scrape.
void statusBar(Canvas& c, const char* title, int page, const char* right, uint32_t now);

void bottomBar(Canvas& c, const char* left, const char* mid, const char* right, bool midActive);

// Tile background. outline = 0 for none.
void tile(Canvas& c, int x, int y, int w, int h, uint8_t outline = 0);

void face(Canvas& c, int cx, int cy, int r, Level level, uint8_t color);

void wifiIcon(Canvas& c, int cx, int base, uint8_t color, bool crossed);

// Horizontal bar filled to frac (0..1).
void levelBar(Canvas& c, int x, int y, int w, int h, float frac, uint8_t color);

// Five coloured segments, filled up to the current level.
void scale5(Canvas& c, int x, int y, int w, int h, Level current);

// Number followed by a muted unit. Returns the total width.
int value(Canvas& c, int x, int base, const char* num, txt::Font f, uint8_t color, const char* unit,
          txt::Font unitFont = txt::S);
int valueWidth(Canvas& c, const char* num, txt::Font f, const char* unit, txt::Font unitFont = txt::S);

// Formats v with fmt, or "--" for NAN.
void fmt(char* buf, size_t len, const char* format, float v);
// "14:32" or "--:--" before the clock is synced.
void timeStr(char* buf, size_t len);
// Compact age: "12s", "5m", "3h", "2d".
void ageStr(char* buf, size_t len, uint32_t ms);

// Centered message box drawn over the screen.
void toast(Canvas& c, const char* msg);

}  // namespace w
