#pragma once
// Shared chrome for the Vaachak apps (Today, tools, games): the theme header
// with a touch Back button, the bottom button hints, and plain boxes for touch
// targets. Every app draws with GfxRenderer and the theme, so they follow the
// reader's look and orientation instead of carrying a UI kit of their own.

#include <GfxRenderer.h>
#include <HalPowerManager.h>
#include <I18n.h>

#include <algorithm>
#include <cstdio>
#include <string>

#include "MappedInputManager.h"
#include "components/UITheme.h"
#include "fontIds.h"

namespace vaachak {

struct Box {
  int x = 0, y = 0, w = 0, h = 0;
  bool contains(int px, int py) const { return px >= x && px < x + w && py >= y && py < y + h; }
  int cx() const { return x + w / 2; }
  int bottom() const { return y + h; }
};

// Content area between the header and the button hints.
struct Area {
  Box body;
};

// Vaachak OS page chrome (docs/UI_DESIGN.md on the X4): title on the left,
// battery on the right, a 2px rule under them, and the footer hints. On touch
// boards a "<" before the title is the Back target.
struct Chrome {
  int left = 0, width = 0, top = 0, ruleY = 0, bodyTop = 0, bodyBottom = 0;
};

constexpr int kChromeRule = 2;

inline Chrome chrome(const GfxRenderer& renderer) {
  int t = 0, r = 0, b = 0, l = 0;
  renderer.getOrientedViewableTRBL(&t, &r, &b, &l);
  const int side = std::max(16, UITheme::getInstance().getMetrics().contentSidePadding);
  Chrome c;
  c.left = l + side;
  c.width = renderer.getScreenWidth() - l - r - 2 * side;
  c.top = t + 10;
  c.ruleY = c.top + renderer.getLineHeight(UI_12_FONT_ID) + 6;
  c.bodyTop = c.ruleY + kChromeRule + 12;
  c.bodyBottom = renderer.getScreenHeight() - b - UITheme::getButtonHintsReserve(renderer) - 8;
  return c;
}

// The content area below the header and above the button hints. Pure layout,
// so loop() can hit-test against the same boxes render() draws.
inline Area contentArea(const GfxRenderer& renderer, const MappedInputManager&) {
  const Chrome c = chrome(renderer);
  Area area;
  area.body = Box{c.left, c.bodyTop, c.width, c.bodyBottom - c.bodyTop};
  return area;
}

// Battery percentage and icon, right-aligned at `right`, centred in a line of height h.
inline void drawBattery(const GfxRenderer& renderer, int right, int y, int h, int pct) {
  constexpr int iconW = 22, iconH = 11;
  const int iconX = right - iconW - 3;
  const int iconY = y + (h - iconH) / 2;
  renderer.drawRect(iconX, iconY, iconW, iconH, 1, true);
  renderer.fillRect(iconX + iconW, iconY + 3, 3, iconH - 6, true);
  if (pct >= 0) {
    const int fill = (iconW - 4) * std::min(pct, 100) / 100;
    if (fill > 0) renderer.fillRect(iconX + 2, iconY + 2, fill, iconH - 4, true);
  }
  char text[8];
  if (pct >= 0) {
    std::snprintf(text, sizeof(text), "%d%%", std::min(pct, 100));
  } else {
    std::snprintf(text, sizeof(text), "--");
  }
  const int tw = renderer.getTextWidth(UI_10_FONT_ID, text);
  renderer.drawText(UI_10_FONT_ID, iconX - 8 - tw, y + (h - renderer.getLineHeight(UI_10_FONT_ID)) / 2, text, true);
}

// Draws the header; `status` replaces the battery when given (e.g. a month name).
inline void drawHeader(const GfxRenderer& renderer, const MappedInputManager& input, const char* title,
                       const char* status = nullptr) {
  const Chrome c = chrome(renderer);
  const int h = renderer.getLineHeight(UI_12_FONT_ID);
  int x = c.left;
  if (input.hasTouchHardware()) {
    renderer.drawText(UI_12_FONT_ID, x, c.top, "<", true, EpdFontFamily::BOLD);
    x += renderer.getTextWidth(UI_12_FONT_ID, "<", EpdFontFamily::BOLD) + 12;
  }
  const std::string fitted = renderer.truncatedText(UI_12_FONT_ID, title, c.width * 2 / 3 - (x - c.left),
                                                    EpdFontFamily::BOLD);
  renderer.drawText(UI_12_FONT_ID, x, c.top, fitted.c_str(), true, EpdFontFamily::BOLD);
  if (status) {
    const int tw = renderer.getTextWidth(UI_10_FONT_ID, status);
    renderer.drawText(UI_10_FONT_ID, c.left + c.width - tw, c.top + (h - renderer.getLineHeight(UI_10_FONT_ID)) / 2,
                      status, true);
  } else {
    drawBattery(renderer, c.left + c.width, c.top, h, powerManager.getBatteryPercentage());
  }
  renderer.fillRect(c.left, c.ruleY, c.width, kChromeRule, true);
}

inline Area drawChrome(GfxRenderer& renderer, const MappedInputManager& input, const char* title,
                       const char* status = nullptr) {
  drawHeader(renderer, input, title, status);
  return contentArea(renderer, input);
}

inline void drawHints(GfxRenderer& renderer, const MappedInputManager& input, const char* confirm,
                      const char* up = nullptr, const char* down = nullptr) {
  const auto labels =
      input.mapLabels(tr(STR_BACK), confirm ? confirm : "", up ? up : tr(STR_DIR_UP), down ? down : tr(STR_DIR_DOWN));
  GUI.drawButtonHints(renderer, labels.btn1, labels.btn2, labels.btn3, labels.btn4);
}

// True when the header's Back target (the left half of the header) was tapped.
// Uses the tap already read this frame, so call it before other tap checks.
inline bool headerBackTapped(const GfxRenderer& renderer, int x, int y) {
  const Chrome c = chrome(renderer);
  return y < c.ruleY + kChromeRule + 6 && x < c.left + c.width / 2;
}

inline bool backRequested(const MappedInputManager& input, const GfxRenderer& renderer) {
  if (input.wasReleased(MappedInputManager::Button::Back)) return true;
  int x = 0, y = 0;
  return input.hasTouchHardware() && input.wasScreenTapped(x, y) && headerBackTapped(renderer, x, y);
}

// An X4 list row: title (and an optional detail line under it) on the left,
// a value on the right. Selected rows are filled dark with white SemiBold
// text; the others get a hairline underneath.
inline int rowHeight(const GfxRenderer& renderer, bool twoLine) {
  return renderer.getLineHeight(UI_12_FONT_ID) + (twoLine ? renderer.getLineHeight(SMALL_FONT_ID) + 2 : 0) + 18;
}

inline void drawRow(const GfxRenderer& renderer, const Box& box, const char* title, const char* detail,
                    const char* value, bool selected) {
  const bool ink = !selected;
  if (selected) {
    renderer.fillRect(box.x, box.y, box.w, box.h, true);
  } else {
    renderer.drawLine(box.x, box.bottom() - 1, box.x + box.w - 1, box.bottom() - 1, true);
  }
  constexpr int padX = 10;
  const int titleH = renderer.getLineHeight(UI_12_FONT_ID);
  const int detailH = detail && *detail ? renderer.getLineHeight(SMALL_FONT_ID) + 2 : 0;
  int y = box.y + (box.h - titleH - detailH) / 2;
  int valueW = 0;
  if (value && *value) {
    valueW = std::min(box.w / 2, renderer.getTextWidth(UI_10_FONT_ID, value) + 16);
    const std::string v = renderer.truncatedText(UI_10_FONT_ID, value, valueW - 16);
    const int vx = box.x + box.w - padX - valueW;
    const int vh = renderer.getLineHeight(UI_10_FONT_ID) + 8;
    const int vy = box.y + (box.h - vh) / 2;
    if (selected) renderer.drawRoundedRect(vx, vy, valueW, vh, 1, 6, false);
    renderer.drawText(UI_10_FONT_ID, vx + 8, vy + 4, v.c_str(), ink);
  }
  const int textW = box.w - 2 * padX - (valueW ? valueW + 8 : 0);
  const std::string t =
      renderer.truncatedText(UI_12_FONT_ID, title, textW, selected ? EpdFontFamily::BOLD : EpdFontFamily::REGULAR);
  renderer.drawText(UI_12_FONT_ID, box.x + padX, y, t.c_str(), ink,
                    selected ? EpdFontFamily::BOLD : EpdFontFamily::REGULAR);
  if (detailH) {
    const std::string d = renderer.truncatedText(SMALL_FONT_ID, detail, textW);
    renderer.drawText(SMALL_FONT_ID, box.x + padX, y + titleH + 2, d.c_str(), ink);
  }
}

// A short caps label above a group: TODAY, COMING UP.
inline int sectionLabel(const GfxRenderer& renderer, int x, int y, const char* text) {
  renderer.drawText(SMALL_FONT_ID, x, y, text, true, EpdFontFamily::BOLD);
  return y + renderer.getLineHeight(SMALL_FONT_ID) + 6;
}

// Text vertically centred in a box (drawText takes the top of the line).
inline void centeredIn(const GfxRenderer& renderer, int font, const Box& box, const char* text, bool black = true,
                       EpdFontFamily::Style style = EpdFontFamily::REGULAR) {
  const std::string fitted = renderer.truncatedText(font, text, box.w - 8, style);
  const int tw = renderer.getTextWidth(font, fitted.c_str(), style);
  const int th = renderer.getLineHeight(font);
  renderer.drawText(font, box.x + (box.w - tw) / 2, box.y + (box.h - th) / 2, fitted.c_str(), black, style);
}

// A rounded button. `filled` draws it inverted, for the selected or armed one.
inline void button(const GfxRenderer& renderer, const Box& box, const char* label, bool filled,
                   int font = UI_12_FONT_ID) {
  if (filled) {
    renderer.fillRect(box.x, box.y, box.w, box.h, true);
  } else {
    renderer.drawRoundedRect(box.x, box.y, box.w, box.h, 2, 6, true);
  }
  centeredIn(renderer, font, box, label, !filled, EpdFontFamily::BOLD);
}

// Wrapped paragraph; returns the y below it.
inline int paragraph(const GfxRenderer& renderer, int font, int x, int y, int width, const char* text, int maxLines,
                     EpdFontFamily::Style style = EpdFontFamily::REGULAR) {
  const int lh = renderer.getLineHeight(font);
  for (const auto& line : renderer.wrappedText(font, text, width, maxLines, style)) {
    renderer.drawText(font, x, y, line.c_str(), true, style);
    y += lh;
  }
  return y;
}

}  // namespace vaachak
