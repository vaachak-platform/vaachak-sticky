// Unit Converter, the Sticky's version of the Vaachak OS X4 tool. Tap a
// category, type a value on the keypad, and every other unit of the category
// shows the converted value; tap one of them to convert from it instead.
// "Mine" lists the rows of /VAACHAK/APPS/UNITS/UNITS.TXT ("cm_to_in|0.3937"),
// the same file the X4 reads, applied to the typed value.
//
// The tables and the typed value live in UnitsCore.h (host-tested).
#pragma once
#include "../toyboxgames/common/tools/kit_game.h"
#include "UnitsCore.h"

namespace unui {
inline constexpr int CHIP_Y = TOPBAR_H + 10, CHIP_H = 50, CHIP_W = 104, CHIP_GAP = 8;
inline TRect chip(int i) { return TRect{20 + (i % 4) * (CHIP_W + CHIP_GAP), CHIP_Y + (i / 4) * (CHIP_H + 6), CHIP_W, CHIP_H}; }
inline constexpr TRect VALUE{20, CHIP_Y + 2 * (CHIP_H + 6) + 6, 440, 68};
inline constexpr int ROW_Y = VALUE.y + VALUE.h + 8, ROW_H = 40, ROWS = 7;
inline TRect row(int i) { return TRect{20, ROW_Y + i * ROW_H, 440, ROW_H}; }
inline constexpr int KEY_Y = ROW_Y + ROWS * ROW_H + 8, KEY_H = 50, KEY_GAP = 4, KEY_W = 107;
// Keys as the core reads them: D delete, C clear, N change sign, 0 for none.
inline constexpr char KEYS[4][4] = {{'7', '8', '9', 'D'}, {'4', '5', '6', 'C'}, {'1', '2', '3', 'N'}, {'0', '0', '.', 0}};
inline TRect key(int r, int k) {
  if (r == 3 && k == 0) return TRect{20, KEY_Y + 3 * (KEY_H + KEY_GAP), 2 * KEY_W + KEY_GAP, KEY_H};
  return TRect{20 + k * (KEY_W + KEY_GAP), KEY_Y + r * (KEY_H + KEY_GAP), KEY_W, KEY_H};
}
inline const char* keyLabel(char k) {
  switch (k) {
    case 'D':
      return "Del";
    case 'C':
      return "Clear";
    case 'N':
      return "+/-";
    case '.':
      return ".";
    default:
      return nullptr;
  }
}
}  // namespace unui

namespace help {
inline constexpr Text UNITS{{
                                "Tap a kind of unit at the top,",
                                "then type a value on the keypad.",
                                "",
                                "Every other unit of that kind",
                                "shows the converted value.",
                                "Tap one to convert from it.",
                                "",
                                "Mine lists your own rows from",
                                "/VAACHAK/APPS/UNITS/UNITS.TXT,",
                                "written as cm_to_in|0.3937.",
                            },
                            false,
                            -1};
}  // namespace help

class UnitsTool : public KitGame {
 public:
  explicit UnitsTool(std::vector<units::Custom> custom) : _custom(std::move(custom)) {}
  const char* title() const override { return "UNIT CONVERTER"; }

#ifdef TOYBOX_HOST
  units::Entry& hostEntry() { return _entry; }
  int hostCategory() const { return _cat; }
  int hostFrom() const { return _from; }
#endif

 protected:
  const help::Text& rulesText() const override { return help::UNITS; }
  const char* helpKey() const override { return "un"; }
  bool isGame() const override { return false; }

  void load() override {
    _cat = geti("un_cat", 0);
    if (_cat < 0 || _cat >= categoryCount()) _cat = 0;
    _from = 0;
    if (!isCustom()) {
      _from = geti("un_from", 0);
      if (_from < 0 || _from >= units::kCategories[_cat].count) _from = 0;
    }
  }
  int extraRows(gk::Row*) override { return 0; }
  bool pick(const char*) override { return false; }

  void renderPlay(ToolsCanvas& c) override {
    using namespace unui;
    for (int i = 0; i < categoryCount(); i++) {
      const TRect r = chip(i);
      gk::choice(c, r, i < units::kBuiltinCount ? units::kCategories[i].name : "Mine", i == _cat);
    }

    // The typed value and the unit it is in.
    tdraw::roundRect(c, VALUE.x, VALUE.y, VALUE.w, VALUE.h, 12, 3, true);
    const char* unit = isCustom() ? "" : units::kCategories[_cat].units[_from].name;
    const int uw = unit[0] ? c.textWidth(unit, TS_LARGE) + 16 : 0;
    c.textClipped(VALUE.x + 16, VALUE.y + (VALUE.h - c.textHeight(TS_HUGE)) / 2, VALUE.w - 32 - uw,
                  _entry.text.c_str(), TS_HUGE, true, true);
    if (unit[0])
      c.text(VALUE.x + VALUE.w - 12 - uw + 8, VALUE.y + (VALUE.h - c.textHeight(TS_LARGE)) / 2, unit, TS_LARGE,
             true);

    const double v = _entry.value();
    if (isCustom()) {
      if (_custom.empty()) {
        c.textCentered(SCREEN_W / 2, ROW_Y + 40, "No rows in UNITS.TXT yet.", TS_MED, true);
        c.textCentered(SCREEN_W / 2, ROW_Y + 80, "Add lines like cm_to_in|0.3937", TS_MED, true);
      }
      for (int i = 0; i < (int)_custom.size() && i < ROWS; i++) {
        const auto& u = _custom[i];
        char left[48];
        if (u.to.empty())
          snprintf(left, sizeof(left), "%s", u.from.c_str());
        else
          snprintf(left, sizeof(left), "%s to %s", u.from.c_str(), u.to.c_str());
        resultRow(c, i, left, units::format(v * u.factor).c_str());
      }
    } else {
      const auto& cat = units::kCategories[_cat];
      int n = 0;
      for (int u = 0; u < cat.count && n < ROWS; u++) {
        if (u == _from) continue;
        resultRow(c, n++, cat.units[u].name, units::format(units::convert(cat, _from, u, v)).c_str());
      }
    }

    for (int r = 0; r < 4; r++)
      for (int k = 0; k < 4; k++) {
        const char ch = KEYS[r][k];
        if (!ch || (r == 3 && k == 1)) continue;  // the wide 0 covers two places
        const TRect t = unui::key(r, k);
        char digit[2] = {ch, 0};
        const char* label = keyLabel(ch);
        c.button(t.x, t.y, t.w, t.h, label ? label : digit, false, label ? TS_MED : TS_LARGE);
      }
  }

  void tapPlay(int x, int y) override {
    using namespace unui;
    for (int i = 0; i < categoryCount(); i++) {
      if (!chip(i).hit(x, y)) continue;
      if (i == _cat) return;
      _cat = i;
      _from = 0;
      prefs().putInt("un_cat", _cat);
      prefs().putInt("un_from", _from);
      host().beep(0);
      host().refresh(false);
      return;
    }
    if (!isCustom()) {
      const auto& cat = units::kCategories[_cat];
      int n = 0;
      for (int u = 0; u < cat.count && n < ROWS; u++) {
        if (u == _from) continue;
        if (row(n++).hit(x, y)) {
          _entry.set(units::convert(cat, _from, u, _entry.value()));
          _from = u;
          prefs().putInt("un_from", _from);
          host().beep(0);
          host().refresh(false);
          return;
        }
      }
    }
    for (int r = 0; r < 4; r++)
      for (int k = 0; k < 4; k++) {
        const char ch = KEYS[r][k];
        if (!ch || (r == 3 && k == 1) || !unui::key(r, k).hit(x, y)) continue;
        if (_entry.key(ch)) {
          host().beep(0);
          host().refresh(false);
        } else {
          host().beep(2);
        }
        return;
      }
  }

 private:
  std::vector<units::Custom> _custom;
  units::Entry _entry;
  int _cat = 0;
  int _from = 0;

  int categoryCount() const { return units::kBuiltinCount + 1; }
  bool isCustom() const { return _cat >= units::kBuiltinCount; }

  void resultRow(ToolsCanvas& c, int i, const char* left, const char* value) {
    const TRect r = unui::row(i);
    const int ty = r.y + (r.h - c.textHeight(TS_MED)) / 2;
    c.textClipped(r.x + 8, ty, 180, left, TS_MED, true, false);
    const int vw = c.textWidth(value, TS_MED, true);
    c.text(r.x + r.w - 8 - vw, ty, value, TS_MED, true, true);
    chrome2::dottedRule(c, r.x, r.y + r.h - 1, r.w);
  }
};
