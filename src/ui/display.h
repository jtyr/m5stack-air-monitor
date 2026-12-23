// Device display: screen buffer, buttons, backlight (M5Unified).
#pragma once

#include <stdint.h>

namespace display {
// Allocates the screen buffer. Call early, before WiFi fragments the heap.
bool begin();
void splash(const char* msg);
// Buttons, backlight and redraws.
void loop(uint32_t now);
void requestRedraw();
// Turns the screen back on and restarts the screen-off timeout.
void wake();
// Turns the screen off until a button press or wake().
void sleep();
// True while the screen is off after the timeout.
bool isAsleep();
void applyBrightness();
void otaProgress(int pct);
// True during the night window (used to keep alerts quiet).
bool isNight();
}  // namespace display
