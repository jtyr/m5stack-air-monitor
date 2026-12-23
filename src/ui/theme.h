// Palette of the 8-bit indexed screen buffer. Colours follow the mockups.
#pragma once

#include <M5GFX.h>
#include <stdint.h>

#include "../model/levels.h"

using Canvas = M5Canvas;

namespace col {
enum : uint8_t {
  Black = 0,
  Text,      // #f5f5f5
  Muted,     // #9ca3af
  Tile,      // #111418
  Line,      // #1f242b
  DotOff,    // #4b5563
  Grid,      // #374151
  Dark,      // #111111 (text on coloured banner)
  White,
  Blue,      // #60a5fa
  Green,     // #34d399
  Yellow,    // #facc15
  Orange,    // #fb923c
  Red,       // #f87171
  Purple,    // #c084fc
  GreenDim,  // the five level colours blended into black
  YellowDim,
  OrangeDim,
  RedDim,
  PurpleDim,
  COUNT
};
}  // namespace col

extern const uint32_t kPaletteRgb[col::COUNT];

void initPalette(Canvas& c);

// Colour of a level (Muted for None).
uint8_t levelColor(Level l);
// Dimmed colour of a level, for chart bands and inactive scale segments.
uint8_t levelDimColor(Level l);
