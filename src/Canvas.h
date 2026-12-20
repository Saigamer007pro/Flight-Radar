// The 240x240 picture. Every pixel is one byte: 0-63 is the green radar glow,
// the rest are fixed colours. That takes half the memory of a normal picture.
#pragma once
#include <math.h>
#include <stdint.h>
#include <string.h>
#include "PixelFont.h"

enum Ink : uint8_t { GLOW = 63, WHITE, MINT, DIM, GOLD, RED, BLACK, GOLD_DARK, INKS };

inline uint32_t colour(uint8_t i) {
  static const uint32_t FIXED[] = {0xF2FFF6, 0x7DFFB8, 0x3FA06C, 0xFFC93C, 0xFF5147, 0x020A06, 0x4A3500};
  if (i > GLOW) return i < INKS ? FIXED[i - GLOW - 1] : 0;
  return (uint32_t)(2 + i * 62 / 63) << 16 | (uint32_t)(9 + i * 225 / 63) << 8 | (uint32_t)(6 + i * 128 / 63);
}

class Canvas {
  static int glyph(char c) {
    if (c >= 'a' && c <= 'z') c -= 32;
    return (c < 32 || c > 126) ? '?' - 32 : c - 32;
  }

 public:
  static constexpr int W = 240, H = 240, C = 120;
  uint8_t px[W * H];

  void dot(int x, int y, uint8_t c) {
    if (x >= 0 && y >= 0 && x < W && y < H) px[y * W + x] = c;
  }
  void glow(int x, int y, int more) {  // makes the green brighter
    if (x < 0 || y < 0 || x >= W || y >= H) return;
    uint8_t& p = px[y * W + x];
    if (p <= GLOW) p = p + more > GLOW ? (uint8_t)GLOW : (uint8_t)(p + more);
  }
  void rect(int x, int y, int w, int h, uint8_t c) {
    for (int j = y; j < y + h; j++)
      for (int i = x; i < x + w; i++) dot(i, j, c);
  }
  template <class F>
  static void trace(float x0, float y0, float x1, float y1, F put) {
    int n = (int)ceilf(fmaxf(fabsf(x1 - x0), fabsf(y1 - y0)));
    for (int i = 0; i <= n; i++) {
      float u = n ? (float)i / n : 0;
      put((int)lroundf(x0 + (x1 - x0) * u), (int)lroundf(y0 + (y1 - y0) * u));
    }
  }
  void line(float x0, float y0, float x1, float y1, int thick, uint8_t c) {
    trace(x0, y0, x1, y1, [&](int x, int y) { rect(x - thick / 2, y - thick / 2, thick, thick, c); });
  }
  static int textWidth(const char* s, int k = 1) {
    int w = 0;
    for (; *s; s++) w += (FONT_BIG.widths[glyph(*s)] + 1) * k;
    return w ? w - k : 0;
  }
  void text(const char* s, int x, int y, uint8_t c, int k = 1) {
    const PixelFont& f = FONT_BIG;
    for (; *s; s++) {
      int g = glyph(*s), w = f.widths[g];
      for (int r = 0; r < f.h; r++)
        for (int b = 0; b < w; b++)
          if ((f.rows[g * f.h + r] >> (w - 1 - b)) & 1) rect(x + b * k, y + r * k, k, k, c);
      x += (w + 1) * k;
    }
  }
  void centred(const char* s, int y, uint8_t c, int k = 1) { text(s, C - textWidth(s, k) / 2, y, c, k); }
  static int fit(const char* s, int room, int k) {  // biggest size up to k that fits
    while (k > 1 && textWidth(s, k) > room) k--;
    return k;
  }
};
