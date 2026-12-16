#pragma once
// Shared chrome for the Vaachak apps (Today, tools, games): the theme header
// with a touch Back button, the bottom button hints, and plain boxes for touch
// targets. Every app draws with GfxRenderer and the theme, so they follow the
// reader's look and orientation instead of carrying a UI kit of their own.

#include <GfxRenderer.h>
#include <I18n.h>

#include "MappedInputManager.h"
#include "components/TouchHeaderBackButton.h"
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

// The content area below the header and above the button hints. Pure layout,
// so loop() can hit-test against the same boxes render() draws.
inline Area contentArea(const GfxRenderer& renderer, const MappedInputManager& input) {
  const auto& metrics = UITheme::getInstance().getMetrics();
  const int top = TouchHeaderBackButton::contentTop(renderer, input) + metrics.verticalSpacing;
  const int bottom = renderer.getScreenHeight() - UITheme::getButtonHintsReserve(renderer) - 8;
  const int side = metrics.contentSidePadding;
  Area area;
  area.body = Box{side, top, renderer.getScreenWidth() - 2 * side, bottom - top};
  return area;
}

inline Area drawChrome(GfxRenderer& renderer, const MappedInputManager& input, const char* title) {
  const Rect header = TouchHeaderBackButton::headerRect(renderer, input);
  if (input.hasTouchHardware()) {
    TouchHeaderBackButton::draw(renderer, header, title, false);
  } else {
    GUI.drawHeader(renderer, header, title);
  }
  return contentArea(renderer, input);
}

inline void drawHints(GfxRenderer& renderer, const MappedInputManager& input, const char* confirm,
                      const char* up = nullptr, const char* down = nullptr) {
  const auto labels =
      input.mapLabels(tr(STR_BACK), confirm ? confirm : "", up ? up : tr(STR_DIR_UP), down ? down : tr(STR_DIR_DOWN));
  GUI.drawButtonHints(renderer, labels.btn1, labels.btn2, labels.btn3, labels.btn4);
}

inline bool backRequested(const MappedInputManager& input, const GfxRenderer& renderer) {
  return input.wasReleased(MappedInputManager::Button::Back) || TouchHeaderBackButton::wasTapped(input, renderer);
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
