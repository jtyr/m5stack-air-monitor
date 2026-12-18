#include "theme.h"

const uint32_t kPaletteRgb[col::COUNT] = {
    0x000000,  // Black
    0xf5f5f5,  // Text
    0x9ca3af,  // Muted
    0x111418,  // Tile
    0x1f242b,  // Line
    0x4b5563,  // DotOff
    0x374151,  // Grid
    0x111111,  // Dark
    0xffffff,  // White
    0x60a5fa,  // Blue
    0x34d399,  // Green
    0xfacc15,  // Yellow
    0xfb923c,  // Orange
    0xf87171,  // Red
    0xc084fc,  // Purple
    0x0a2a1f,  // GreenDim
    0x33290a,  // YellowDim
    0x3a2414,  // OrangeDim
    0x3f2222,  // RedDim
    0x2e2638,  // PurpleDim
};

void initPalette(Canvas& c) {
  for (uint8_t i = 0; i < col::COUNT; i++) {
    uint32_t rgb = kPaletteRgb[i];
    c.setPaletteColor(i, (rgb >> 16) & 0xff, (rgb >> 8) & 0xff, rgb & 0xff);
  }
}

uint8_t levelColor(Level l) {
  switch (l) {
    case Level::Good: return col::Green;
    case Level::Moderate: return col::Yellow;
    case Level::Poor: return col::Orange;
    case Level::Bad: return col::Red;
    case Level::Severe: return col::Purple;
    default: return col::Muted;
  }
}

uint8_t levelDimColor(Level l) {
  switch (l) {
    case Level::Good: return col::GreenDim;
    case Level::Moderate: return col::YellowDim;
    case Level::Poor: return col::OrangeDim;
    case Level::Bad: return col::RedDim;
    case Level::Severe: return col::PurpleDim;
    default: return col::Tile;
  }
}
