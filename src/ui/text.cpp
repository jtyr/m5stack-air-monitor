#include "text.h"

#include <string.h>

namespace txt {

const Font XS = &fonts::DejaVu9;
const Font S = &fonts::DejaVu12;
const Font M = &fonts::FreeSans9pt7b;
const Font MB = &fonts::FreeSansBold9pt7b;
const Font L = &fonts::FreeSansBold12pt7b;
const Font XL = &fonts::FreeSansBold18pt7b;

static const lgfx::GFXglyph* glyph(Font f, char ch) {
  auto g = static_cast<const lgfx::GFXfont*>(f);
  if ((uint8_t)ch < g->first || (uint8_t)ch > g->last) return nullptr;
  return &g->glyph[(uint8_t)ch - g->first];
}

int cap(Font f) {
  auto g = glyph(f, 'H');
  return g ? g->height : 8;
}

static bool isBold(Font f) { return f == MB || f == L || f == XL; }

// Smaller font used for sub- and superscripts.
static Font smaller(Font f) {
  if (f == XL) return MB;
  if (f == L || f == MB) return S;
  return XS;
}

enum class Sym : uint8_t { None, Sub2, Sup3, Micro, Degree, Dot, LAngle, RAngle, Up, Down, Minus };

// Decodes one special symbol at s. Returns the number of bytes consumed (0 = plain byte).
static int decode(const char* s, Sym& sym) {
  const uint8_t* u = (const uint8_t*)s;
  sym = Sym::None;
  if (u[0] == 0xC2) {
    switch (u[1]) {
      case 0xB5: sym = Sym::Micro; return 2;
      case 0xB0: sym = Sym::Degree; return 2;
      case 0xB3: sym = Sym::Sup3; return 2;
      case 0xB7: sym = Sym::Dot; return 2;
      default: break;
    }
  } else if (u[0] == 0xE2) {
    if (u[1] == 0x82 && u[2] == 0x82) { sym = Sym::Sub2; return 3; }
    if (u[1] == 0x80 && u[2] == 0xB9) { sym = Sym::LAngle; return 3; }
    if (u[1] == 0x80 && u[2] == 0xBA) { sym = Sym::RAngle; return 3; }
    if (u[1] == 0x80 && u[2] == 0x93) { sym = Sym::Minus; return 3; }  // en dash
    if (u[1] == 0x88 && u[2] == 0x92) { sym = Sym::Minus; return 3; }  // minus sign
    if (u[1] == 0x96 && u[2] == 0xB2) { sym = Sym::Up; return 3; }
    if (u[1] == 0x96 && u[2] == 0xBC) { sym = Sym::Down; return 3; }
  }
  if (u[0] >= 0x80) {
    // Unknown multi-byte character: skip it.
    int n = (u[0] >= 0xF0) ? 4 : (u[0] >= 0xE0) ? 3 : 2;
    for (int i = 1; i < n; i++)
      if (!u[i]) return i;
    return n;
  }
  return 0;
}

static int runWidth(Canvas& c, Font f, const char* run) {
  c.setFont(f);
  return c.textWidth(run);
}

// Draws (or only measures when draw == false) one symbol, returns its advance.
static int symbol(Canvas& c, Font f, Sym sym, int x, int base, uint8_t color, bool draw) {
  int h = cap(f);
  int stroke = isBold(f) ? (h >= 20 ? 3 : 2) : 1;
  switch (sym) {
    case Sym::Sub2:
    case Sym::Sup3: {
      Font sf = smaller(f);
      const char* t = sym == Sym::Sub2 ? "2" : "3";
      int w = runWidth(c, sf, t);
      if (draw) {
        int y = sym == Sym::Sub2 ? base + h / 4 : base - h + cap(sf) - 1;
        c.setFont(sf);
        c.setTextColor(color);
        c.drawString(t, x, y);
      }
      return w;
    }
    case Sym::Micro: {
      int w = runWidth(c, f, "u");
      if (draw) {
        c.setFont(f);
        c.setTextColor(color);
        c.drawString("u", x, base);
        auto g = glyph(f, 'u');
        int gx = x + (g ? g->xOffset : 1);
        c.fillRect(gx, base - 1, stroke, h / 4 + 1, color);
      }
      return w;
    }
    case Sym::Degree: {
      int r = h >= 16 ? 3 : 2;
      if (draw) {
        int cy = base - h + r;
        c.drawCircle(x + r + 1, cy, r, color);
        if (stroke > 1) c.drawCircle(x + r + 1, cy, r - 1, color);
      }
      return 2 * r + 3;
    }
    case Sym::Dot: {
      int r = h >= 16 ? 2 : 1;
      int w = 2 * r + 7;
      if (draw) c.fillCircle(x + w / 2, base - h / 2 + 1, r, color);
      return w;
    }
    case Sym::LAngle:
    case Sym::RAngle: {
      int hh = h * 2 / 5;
      int w = hh + 4;
      if (draw) {
        int cy = base - h / 2;
        int tip = sym == Sym::LAngle ? x + 1 : x + hh + 1;
        int end = sym == Sym::LAngle ? x + hh + 1 : x + 1;
        for (int s = 0; s < stroke; s++) {
          c.drawLine(end + s, cy - hh, tip + s, cy, color);
          c.drawLine(tip + s, cy, end + s, cy + hh, color);
        }
      }
      return w;
    }
    case Sym::Up:
    case Sym::Down: {
      int w = h;
      if (draw) {
        int top = base - h + 1, bot = base - 1;
        if (sym == Sym::Up) {
          c.fillTriangle(x, bot, x + w - 2, bot, x + (w - 2) / 2, top, color);
        } else {
          c.fillTriangle(x, top, x + w - 2, top, x + (w - 2) / 2, bot, color);
        }
      }
      return w + 3;
    }
    case Sym::Minus: {
      int w = runWidth(c, f, "-");
      if (draw) c.fillRect(x + 1, base - h / 2 - stroke / 2, w - 2, stroke, color);
      return w;
    }
    default:
      return 0;
  }
}

// Walks the string, measuring or drawing. Returns the total width.
static int walk(Canvas& c, int x, int base, const char* s, Font f, uint8_t color, bool draw) {
  char run[96];
  size_t n = 0;
  int x0 = x;
  auto flush = [&]() {
    if (!n) return;
    run[n] = 0;
    int w = runWidth(c, f, run);
    if (draw) {
      c.setTextColor(color);
      c.drawString(run, x, base);
    }
    x += w;
    n = 0;
  };
  while (*s) {
    Sym sym;
    int used = decode(s, sym);
    if (used == 0) {
      if (n >= sizeof(run) - 1) flush();
      run[n++] = *s++;
      continue;
    }
    flush();
    x += symbol(c, f, sym, x, base, color, draw);
    s += used;
  }
  flush();
  return x - x0;
}

int width(Canvas& c, Font f, const char* s) {
  c.setTextDatum(textdatum_t::baseline_left);
  return walk(c, 0, 0, s, f, 0, false);
}

int draw(Canvas& c, int x, int baseline, const char* s, Font f, uint8_t color, Align a) {
  c.setTextDatum(textdatum_t::baseline_left);
  int w = (a == Left) ? 0 : width(c, f, s);
  if (a == Center) x -= w / 2;
  if (a == Right) x -= w;
  return walk(c, x, baseline, s, f, color, true);
}

int drawFit(Canvas& c, int x, int baseline, int max_w, const char* s, Font f, uint8_t color,
            Align a) {
  static const Font chain[] = {XL, L, MB, M, S, XS};
  bool found = false;
  for (Font cand : chain) {
    if (cand == f) found = true;
    if (!found) continue;
    if (width(c, cand, s) <= max_w || cand == XS) return draw(c, x, baseline, s, cand, color, a);
  }
  return draw(c, x, baseline, s, f, color, a);
}

}  // namespace txt
