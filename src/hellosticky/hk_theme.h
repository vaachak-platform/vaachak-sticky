#pragma once
#include <cstdint>
#include "hk_sprites.h"

namespace hellosticky {

// Pass a lambda wrapping CrossNext's pixel draw: [&](int x, int y, bool black) { ... }
template <typename PixelFn>
inline void drawSprite(PixelFn&& setPixel, int x, int y, const Sprite1Bit& s, int scale = 1, bool black = true) {
  const int stride = (s.width + 7) / 8;
  for (int row = 0; row < s.height; ++row) {
    for (int col = 0; col < s.width; ++col) {
      uint8_t byte = pgm_read_byte(&s.data[row * stride + (col / 8)]);
      if (byte & (0x80 >> (col % 8))) {
        for (int sy = 0; sy < scale; ++sy) {
          for (int sx = 0; sx < scale; ++sx) {
            setPixel(x + col * scale + sx, y + row * scale + sy, black);
          }
        }
      }
    }
  }
}

template <typename PixelFn>
inline void drawRoundedRect(PixelFn&& setPixel, int x, int y, int w, int h, int r, bool black = true) {
  // Horizontal & vertical edges
  for (int i = x + r; i < x + w - r; ++i) {
    setPixel(i, y, black);
    setPixel(i, y + h - 1, black);
  }
  for (int j = y + r; j < y + h - r; ++j) {
    setPixel(x, j, black);
    setPixel(x + w - 1, j, black);
  }
  // Midpoint circle corners
  int cx = r, cy = 0, err = 1 - r;
  while (cx >= cy) {
    auto plotCorners = [&](int dx, int dy) {
      setPixel(x + r - dx,         y + r - dy,         black);
      setPixel(x + w - 1 - r + dx, y + r - dy,         black);
      setPixel(x + r - dx,         y + h - 1 - r + dy, black);
      setPixel(x + w - 1 - r + dx, y + h - 1 - r + dy, black);
    };
    plotCorners(cx, cy);
    plotCorners(cy, cx);
    ++cy;
    if (err < 0) err += 2 * cy + 1;
    else { --cx; err += 2 * (cy - cx) + 1; }
  }
}

// Sanrio-style double-line stationery border with corner motifs (800x480)
template <typename PixelFn>
inline void drawStationeryFrame(PixelFn&& setPixel, int w = 800, int h = 480) {
  drawRoundedRect(setPixel, 8, 8, w - 16, h - 16, 16, true);
  drawRoundedRect(setPixel, 14, 14, w - 28, h - 28, 12, true);
  // Corner accents: Star (TL), Apple (TR), Heart (BL), Milk (BR)
  drawSprite(setPixel, 22, 22, kSpriteStar, 1, true);
  drawSprite(setPixel, w - 34, 22, kSpriteApple, 1, true);
  drawSprite(setPixel, 22, h - 34, kSpriteHeart, 1, true);
  drawSprite(setPixel, w - 34, h - 34, kSpriteMilk, 1, true);
}

}  // namespace hellosticky