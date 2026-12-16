#include "HomeView.h"

#include <I18n.h>

#include <algorithm>
#include <cstdio>

#include "FsHelpers.h"
#include "components/UiAppHelpers.h"
#include "components/icons/vaachakIcons.h"
#include "fontIds.h"

namespace vaachak::home {

namespace {
// Geometry from Vaachak OS (apps/home.rs): grid gap, card padding, text gap,
// "Also reading" strip and progress bar heights.
constexpr int kTopGap = 10;
constexpr int kGap = 10;
constexpr int kPadX = 14;
constexpr int kPadY = 10;
constexpr int kTextGap = 5;
constexpr int kAlsoH = 44;
constexpr int kProgressH = 10;
constexpr int kProgressLabelW = 64;
constexpr int kRule = 2;

constexpr int kHeaderFont = UI_12_FONT_ID;
constexpr int kMetaFont = UI_10_FONT_ID;
constexpr int kTitleFont = UI_12_FONT_ID;
constexpr int kSubFont = SMALL_FONT_ID;

struct TileText {
  StrId title;
  StrId sub;
  const freeink::Icon* icon;
};

const TileText& tileText(const int i) {
  static const TileText kTiles[kTileCount] = {
      {StrId::STR_LIBRARY, StrId::STR_VK_LIBRARY_SUB, &icon_book_marked_32},
      {StrId::STR_VK_GET_BOOKS, StrId::STR_VK_GET_BOOKS_SUB, &icon_lyra_transfer_32},
      {StrId::STR_VK_PRODUCTIVITY, StrId::STR_VK_PRODUCTIVITY_SUB, &icon_calendar_days_32},
      {StrId::STR_VK_TOOLS, StrId::STR_VK_TOOLS_SUB, &icon_wrench_32},
      {StrId::STR_VK_GAMES, StrId::STR_VK_GAMES_SUB, &icon_gamepad_32},
      {StrId::STR_SETTINGS_TITLE, StrId::STR_VK_SETTINGS_SUB, &icon_lyra_settings_32},
  };
  return kTiles[i];
}

// Text inside a width, vertically centred on a line box, left or right aligned.
void label(const GfxRenderer& r, int font, int x, int y, int w, int h, const char* text, bool black,
           EpdFontFamily::Style style = EpdFontFamily::REGULAR, bool right = false) {
  if (w <= 0 || !text || !*text) return;
  const std::string fitted = r.truncatedText(font, text, w, style);
  const int tw = r.getTextWidth(font, fitted.c_str(), style);
  const int ty = y + (h - r.getLineHeight(font)) / 2;
  r.drawText(font, right ? x + w - tw : x, ty, fitted.c_str(), black, style);
}

void drawBattery(const GfxRenderer& r, int right, int y, int h, int pct) {
  constexpr int iconW = 22, iconH = 11;
  const int iconX = right - iconW - 3;
  const int iconY = y + (h - iconH) / 2;
  r.drawRect(iconX, iconY, iconW, iconH, 1, true);
  r.fillRect(iconX + iconW, iconY + 3, 3, iconH - 6, true);
  if (pct >= 0) {
    const int fill = (iconW - 4) * std::min(pct, 100) / 100;
    if (fill > 0) r.fillRect(iconX + 2, iconY + 2, fill, iconH - 4, true);
  }
  char text[8];
  if (pct >= 0) {
    std::snprintf(text, sizeof(text), "%d%%", std::min(pct, 100));
  } else {
    std::snprintf(text, sizeof(text), "--");
  }
  const int tw = r.getTextWidth(kMetaFont, text);
  label(r, kMetaFont, iconX - 8 - tw, y, tw, h, text, true);
}

void drawCard(const GfxRenderer& r, const Box& b, const Data& d, bool focused) {
  // Always dark, as on the X4; a white frame inside the edge shows focus.
  r.fillRect(b.x, b.y, b.w, b.h, true);
  if (focused) r.drawRect(b.x + 4, b.y + 4, b.w - 8, b.h - 8, 2, false);

  const int x = b.x + kPadX;
  const int w = b.w - 2 * kPadX;
  const int metaH = r.getLineHeight(kMetaFont);
  const int titleH = r.getLineHeight(kTitleFont);
  int y = b.y + kPadY + 3;

  label(r, kMetaFont, x, y, w, metaH, d.hasBook ? tr(STR_VK_CONTINUE_READING_CAPS) : tr(STR_VK_START_READING_CAPS), false,
        EpdFontFamily::BOLD);
  y += metaH + kTextGap;

  if (!d.hasBook) {
    label(r, kTitleFont, x, y, w, titleH, tr(STR_VK_NO_BOOK_OPEN), false);
    y += titleH + kTextGap;
    label(r, kMetaFont, x, y, w, metaH, tr(STR_VK_CHOOSE_FROM_LIBRARY), false);
    return;
  }

  label(r, kTitleFont, x, y, w, titleH, d.title.c_str(), false, EpdFontFamily::BOLD);
  y += titleH + kTextGap;
  label(r, kMetaFont, x, y, w, metaH, d.author.c_str(), false);
  y += metaH + kTextGap;
  label(r, kMetaFont, x, y, w, metaH, d.meta.c_str(), false);
  y += metaH + kTextGap;

  if (d.progress < 0) return;
  const int pct = std::min(d.progress, 100);
  const int barW = w - kProgressLabelW;
  r.drawRect(x, y, barW, kProgressH, 2, false);
  const int fill = barW * pct / 100;
  if (fill > 0) r.fillRect(x, y, fill, kProgressH, false);
  char text[8];
  std::snprintf(text, sizeof(text), "%d%%", pct);
  label(r, kMetaFont, x + barW, y + kProgressH / 2 - metaH / 2, kProgressLabelW, metaH, text, false,
        EpdFontFamily::REGULAR, true);
}

void drawAlso(const GfxRenderer& r, const Box& b, const Data& d) {
  r.drawRect(b.x, b.y, b.w, b.h, 2, true);
  const int x = b.x + kPadX;
  const int labelW = std::min(132, b.w / 3);
  const int kindW = 56;
  label(r, kSubFont, x, b.y, labelW, b.h, tr(STR_VK_ALSO_READING_CAPS), true, EpdFontFamily::BOLD);
  const int titleX = x + labelW;
  const int titleW = b.w - 2 * kPadX - labelW - kindW;
  if (d.hasAlso) {
    label(r, kMetaFont, titleX, b.y, titleW, b.h, d.alsoTitle.c_str(), true, EpdFontFamily::BOLD);
    label(r, kSubFont, titleX + titleW, b.y, kindW, b.h, d.alsoKind.c_str(), true, EpdFontFamily::REGULAR, true);
  } else {
    label(r, kSubFont, titleX, b.y, titleW + kindW, b.h, tr(STR_VK_NOTHING_ELSE_OPEN), true);
  }
}

void drawTile(const GfxRenderer& r, const Box& b, int index, bool selected) {
  if (selected) {
    r.fillRect(b.x, b.y, b.w, b.h, true);
  } else {
    r.drawRect(b.x, b.y, b.w, b.h, 2, true);
  }
  const bool ink = !selected;
  const auto& t = tileText(index);
  const int x = b.x + kPadX;
  const int w = b.w - 2 * kPadX;

  drawLucideIcon(r, *t.icon, x - 2, b.y + kPadY + 2, ink);

  // Name and description sit at the bottom of the tile.
  const int titleH = r.getLineHeight(kTitleFont);
  const int subH = r.getLineHeight(kSubFont);
  // Room for two subtitle lines in every tile, so the titles line up.
  const auto subLines = r.wrappedText(kSubFont, I18n::getInstance().get(t.sub), w, 2);
  int y = b.bottom() - kPadY - titleH - kTextGap - 2 * subH;
  label(r, kTitleFont, x, y, w, titleH, I18n::getInstance().get(t.title), ink, EpdFontFamily::BOLD);
  y += titleH + kTextGap;
  for (const auto& line : subLines) {
    r.drawText(kSubFont, x, y, line.c_str(), ink);
    y += subH;
  }
}
}  // namespace

Layout layout(const GfxRenderer& renderer) {
  int top = 0, right = 0, bottom = 0, left = 0;
  renderer.getOrientedViewableTRBL(&top, &right, &bottom, &left);
  const int side = std::max(16, UITheme::getInstance().getMetrics().contentSidePadding);
  const int screenW = renderer.getScreenWidth();
  const int screenH = renderer.getScreenHeight();

  Layout l;
  l.left = left + side;
  l.width = screenW - left - right - 2 * side;
  l.headerY = top + kTopGap;
  l.ruleY = l.headerY + renderer.getLineHeight(kHeaderFont) + 6;
  l.todayY = l.ruleY + kRule + 8;

  const int metaH = renderer.getLineHeight(kMetaFont);
  const int titleH = renderer.getLineHeight(kTitleFont);
  const int cardY = l.todayY + metaH + 8;
  const int cardH = 2 * kPadY + 3 * metaH + titleH + kProgressH + 4 * kTextGap + 14;
  l.card = Box{l.left, cardY, l.width, cardH};
  l.also = Box{l.left, l.card.bottom() + kGap, l.width, kAlsoH};

  const int gridTop = l.also.bottom() + kGap;
  const int gridBottom = screenH - bottom - UITheme::getButtonHintsReserve(renderer) - kGap;
  const int tileW = (l.width - kGap) / 2;
  const int tileH = std::max(40, (gridBottom - gridTop - 2 * kGap) / 3);
  for (int i = 0; i < kTileCount; ++i) {
    const int col = i % 2;
    const int row = i / 2;
    l.tiles[i] = Box{l.left + col * (tileW + kGap), gridTop + row * (tileH + kGap), tileW, tileH};
  }
  return l;
}

void draw(const GfxRenderer& r, const Layout& l, const Data& d, const int selected) {
  const int headerH = r.getLineHeight(kHeaderFont);
  label(r, kHeaderFont, l.left, l.headerY, l.width / 2, headerH, tr(STR_CROSSINK), true, EpdFontFamily::BOLD);
  drawBattery(r, l.left + l.width, l.headerY, headerH, d.battery);
  r.fillRect(l.left, l.ruleY, l.width, kRule, true);

  label(r, kMetaFont, l.left, l.todayY, l.width, r.getLineHeight(kMetaFont), d.todayLine.c_str(), true);
  drawCard(r, l.card, d, selected == 0);
  drawAlso(r, l.also, d);
  for (int i = 0; i < kTileCount; ++i) drawTile(r, l.tiles[i], i, selected == i + 1);
}

const char* bookKind(const std::string& path) {
  if (FsHelpers::hasEpubExtension(path)) return "EPUB";
  if (FsHelpers::hasXtcExtension(path)) return "XTC";
  if (FsHelpers::hasTxtExtension(path)) return "TXT";
  if (FsHelpers::hasMarkdownExtension(path)) return "MD";
  return "File";
}

int moveSelection(const int selected, const MappedInputManager::Button button) {
  using B = MappedInputManager::Button;
  switch (button) {
    case B::Left:
      return (selected + kSelectableCount - 1) % kSelectableCount;
    case B::Right:
      return (selected + 1) % kSelectableCount;
    case B::Up:
      if (selected == 0) return kSelectableCount - 2;  // bottom-left tile
      return selected <= 2 ? 0 : selected - 2;
    case B::Down:
      if (selected == 0) return 1;
      return selected + 2 < kSelectableCount ? selected + 2 : 0;
    default:
      return selected;
  }
}

}  // namespace vaachak::home
