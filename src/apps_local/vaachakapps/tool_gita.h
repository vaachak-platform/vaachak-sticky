// Daily Gita quote, the Sticky's version of the Vaachak OS X4 tool. Opens on
// the day's quote from /VAACHAK/APPS/BGQUOTE/QUOTES.TXT (or a few built-in
// ones without the file); Previous and Next, or the side buttons, leaf
// through the rest.
#pragma once
#include <algorithm>

#include "../toyboxgames/common/tools/kit_game.h"
#include "GitaCore.h"

namespace gtui {
inline constexpr TRect PREV{20, SCREEN_H - 96, 214, 66};
inline constexpr TRect NEXT{246, SCREEN_H - 96, 214, 66};
inline constexpr TRect TODAY{140, SCREEN_H - 176, 200, 56};
}  // namespace gtui

class GitaTool : public ToolApp {
 public:
  GitaTool(std::vector<gita::Quote> quotes, int dayOfYear, bool fromFile, std::string dateLabel)
      : _quotes(std::move(quotes)), _fromFile(fromFile), _date(std::move(dateLabel)) {
    if (_quotes.empty()) {
      _quotes = gita::builtin();
      _fromFile = false;
    }
    _today = gita::pick(dayOfYear, (int)_quotes.size());
    _shown = _today;
  }
  const char* title() const override { return "GITA QUOTE"; }

  void render(ToolsCanvas& c) override {
    host().topBar(title());
    const auto& q = _quotes[_shown];
    const int w = c.width();
    int y = TOPBAR_H + 24;
    if (!_date.empty()) {
      c.textTrackedCentered(w / 2, y, _date.c_str(), TS_SMALL, true, false, 2);
      y += c.textHeight(TS_SMALL) + 24;
    }

    // The quote, as large as fits: TS_LARGE first, TS_MED for a long one.
    const int textW = w - 60;
    const int top = y, bottom = gtui::TODAY.y - 70;
    TSize sz = TS_LARGE;
    auto lines = wrapAt(c, q.text, textW, sz);
    const int gap = 10;
    if ((int)lines.size() * (c.textHeight(sz) + gap) > bottom - top) {
      sz = TS_MED;
      lines = wrapAt(c, q.text, textW, sz);
    }
    const int lineH = c.textHeight(sz) + gap;
    int ly = top + std::max(0, (bottom - top - (int)lines.size() * lineH) / 2);
    for (const auto& line : lines) {
      if (ly + lineH > bottom + gap) break;
      c.textCentered(w / 2, ly, line.c_str(), sz, true, false);
      ly += lineH;
    }
    c.textCentered(w / 2, bottom + 16, q.reference.c_str(), TS_MED, true, true);

    if (_shown != _today) c.button(gtui::TODAY.x, gtui::TODAY.y, gtui::TODAY.w, gtui::TODAY.h, "Today", false);
    c.button(gtui::PREV.x, gtui::PREV.y, gtui::PREV.w, gtui::PREV.h, "Previous", false, TS_LARGE);
    c.button(gtui::NEXT.x, gtui::NEXT.y, gtui::NEXT.w, gtui::NEXT.h, "Next", true, TS_LARGE);
    if (!_fromFile) {
      c.textCentered(w / 2, gtui::PREV.y - 30, "Add QUOTES.TXT to /VAACHAK/APPS/BGQUOTE", TS_SMALL, true);
    }
  }

  void onTap(int x, int y) override {
    if (host().isBackTap(x, y)) {
      host().beep(1);
      host().goHub();
      return;
    }
    if (gtui::PREV.hit(x, y)) return step(-1);
    if (gtui::NEXT.hit(x, y)) return step(1);
    if (_shown != _today && gtui::TODAY.hit(x, y)) {
      _shown = _today;
      host().beep(1);
      host().refresh(false);
    }
  }

  bool onButton(SideBtn b) override {
    if (b == SideBtn::Up) step(-1);
    else if (b == SideBtn::Down) step(1);
    else return false;
    return true;
  }

#ifdef TOYBOX_HOST
  int hostShown() const { return _shown; }
#endif

 private:
  std::vector<gita::Quote> _quotes;
  bool _fromFile;
  std::string _date;
  int _today = 0;
  int _shown = 0;

  void step(int by) {
    const int n = (int)_quotes.size();
    _shown = ((_shown + by) % n + n) % n;
    host().beep(0);
    host().refresh(false);
  }

  static std::vector<std::string> wrapAt(ToolsCanvas& c, const std::string& text, int width, TSize sz) {
    return gita::wrap(text, width, [&](const char* s) { return c.textWidth(s, sz); });
  }
};
