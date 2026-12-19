// Text drawing on top of the ASCII-only built-in fonts.
//
// The text is UTF-8. A few symbols that the fonts lack are drawn by hand:
// ₂ (subscript), ³ (superscript), µ, °, ·, ‹, ›, ▲, ▼, − and –.
// All positions use the text baseline as the y coordinate.
#pragma once

#include "theme.h"

namespace txt {

using Font = const lgfx::IFont*;

extern const Font XS;   // DejaVu 9: tiny labels
extern const Font S;    // DejaVu 12: labels, muted text
extern const Font M;    // FreeSans 9pt: body text
extern const Font MB;   // FreeSans Bold 9pt
extern const Font L;    // FreeSans Bold 12pt: tile values
extern const Font XL;   // FreeSans Bold 18pt: large values

enum Align : uint8_t { Left, Center, Right };

// Height of a capital letter in pixels.
int cap(Font f);
int width(Canvas& c, Font f, const char* s);
// Draws s and returns its width.
int draw(Canvas& c, int x, int baseline, const char* s, Font f, uint8_t color, Align a = Left);

// Draws s shrunk to fit max_w by falling back to smaller fonts. Returns width.
int drawFit(Canvas& c, int x, int baseline, int max_w, const char* s, Font f, uint8_t color,
            Align a = Left);

}  // namespace txt
