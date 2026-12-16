#include "UnitsActivity.h"

#include <cstdio>

#include "vaachak/common/SdText.h"

namespace {
// Keys as UnitsCore reads them: D delete, C clear, N change sign, 0 for none.
constexpr char kKeys[4][4] = {{'7', '8', '9', 'D'}, {'4', '5', '6', 'C'}, {'1', '2', '3', 'N'}, {'0', '0', '.', 0}};

const char* keyLabel(const char k) {
  switch (k) {
    case 'D':
      return "Del";
    case 'C':
      return "Clear";
    case 'N':
      return "+/-";
    default:
      return nullptr;
  }
}

bool skipKey(const int r, const int k) { return !kKeys[r][k] || (r == 3 && k == 1); }
}  // namespace

void UnitsActivity::onEnter() {
  Activity::onEnter();
  custom = units::parseCustom(vaachak::readLines(units::kUnitsPath, 8 * 1024));
  requestUpdate();
}

UnitsActivity::Layout UnitsActivity::layout() const {
  const auto b = vaachak::contentArea(renderer, mappedInput).body;
  Layout l;
  constexpr int gap = 6;
  constexpr int perRow = 4;
  const int chipW = (b.w - (perRow - 1) * gap) / perRow;
  constexpr int chipH = 44;
  for (int i = 0; i < kChipCount; ++i) {
    l.chips[i] = vaachak::Box{b.x + (i % perRow) * (chipW + gap), b.y + (i / perRow) * (chipH + gap), chipW, chipH};
  }
  const int valueY = b.y + 2 * (chipH + gap) + 4;
  l.value = vaachak::Box{b.x, valueY, b.w, 64};

  const int keyW = (b.w - 3 * gap) / 4;
  const int keyH = 50;
  const int keyTop = b.bottom() - 4 * keyH - 3 * gap;
  for (int r = 0; r < 4; ++r) {
    for (int k = 0; k < 4; ++k) {
      const int w = (r == 3 && k == 0) ? 2 * keyW + gap : keyW;
      l.keys[r][k] = vaachak::Box{b.x + k * (keyW + gap), keyTop + r * (keyH + gap), w, keyH};
    }
  }
  l.rowX = b.x;
  l.rowW = b.w;
  l.rowY = l.value.bottom() + 8;
  l.rowH = 38;
  l.rows = (keyTop - 8 - l.rowY) / l.rowH;
  if (l.rows < 0) l.rows = 0;
  return l;
}

void UnitsActivity::selectCategory(const int index) {
  cat = ((index % kChipCount) + kChipCount) % kChipCount;
  from = 0;
  requestUpdate();
}

void UnitsActivity::loop() {
  if (vaachak::backRequested(mappedInput, renderer)) {
    finish();
    return;
  }
  using B = MappedInputManager::Button;
  if (mappedInput.wasReleased(B::Up)) return selectCategory(cat - 1);
  if (mappedInput.wasReleased(B::Down)) return selectCategory(cat + 1);
  if (!isCustom() && (mappedInput.wasReleased(B::Left) || mappedInput.wasReleased(B::Right))) {
    const auto& c = units::kCategories[cat];
    const int next = mappedInput.wasReleased(B::Left) ? from - 1 : from + 1;
    const int to = ((next % c.count) + c.count) % c.count;
    entry.set(units::convert(c, from, to, entry.value()));
    from = to;
    requestUpdate();
    return;
  }

  int x = 0, y = 0;
  if (!mappedInput.wasScreenTapped(x, y)) return;
  const Layout l = layout();
  for (int i = 0; i < kChipCount; ++i) {
    if (l.chips[i].contains(x, y)) {
      if (i != cat) selectCategory(i);
      return;
    }
  }
  if (!isCustom()) {
    const auto& c = units::kCategories[cat];
    int n = 0;
    for (int u = 0; u < c.count && n < l.rows; ++u) {
      if (u == from) continue;
      const vaachak::Box row{l.rowX, l.rowY + n++ * l.rowH, l.rowW, l.rowH};
      if (row.contains(x, y)) {
        entry.set(units::convert(c, from, u, entry.value()));
        from = u;
        requestUpdate();
        return;
      }
    }
  }
  for (int r = 0; r < 4; ++r) {
    for (int k = 0; k < 4; ++k) {
      if (skipKey(r, k) || !l.keys[r][k].contains(x, y)) continue;
      if (entry.key(kKeys[r][k])) requestUpdate();
      return;
    }
  }
}

void UnitsActivity::render(RenderLock&&) {
  renderer.clearScreen();
  vaachak::drawChrome(renderer, mappedInput, tr(STR_VK_UNIT_CONVERTER));
  const Layout l = layout();

  for (int i = 0; i < kChipCount; ++i) {
    vaachak::button(renderer, l.chips[i], i < units::kBuiltinCount ? units::kCategories[i].name : tr(STR_VK_MINE),
                    i == cat, UI_10_FONT_ID);
  }

  // The typed value and the unit it is in.
  renderer.drawRoundedRect(l.value.x, l.value.y, l.value.w, l.value.h, 3, 10, true);
  const char* unit = isCustom() ? "" : units::kCategories[cat].units[from].name;
  const int uw = unit[0] ? renderer.getTextWidth(UI_12_FONT_ID, unit, EpdFontFamily::BOLD) + 16 : 0;
  const int lh = renderer.getLineHeight(UI_12_FONT_ID);
  const std::string shown =
      renderer.truncatedText(UI_12_FONT_ID, entry.text.c_str(), l.value.w - 32 - uw, EpdFontFamily::BOLD);
  renderer.drawText(UI_12_FONT_ID, l.value.x + 16, l.value.y + (l.value.h - lh) / 2, shown.c_str(), true,
                    EpdFontFamily::BOLD);
  if (unit[0]) {
    renderer.drawText(UI_12_FONT_ID, l.value.x + l.value.w - uw, l.value.y + (l.value.h - lh) / 2, unit, true,
                      EpdFontFamily::BOLD);
  }

  const double v = entry.value();
  const int rowLh = renderer.getLineHeight(UI_10_FONT_ID);
  auto resultRow = [&](const int i, const char* left, const char* value) {
    const int y = l.rowY + i * l.rowH;
    const int ty = y + (l.rowH - rowLh) / 2;
    const int vw = renderer.getTextWidth(UI_10_FONT_ID, value, EpdFontFamily::BOLD);
    renderer.drawText(UI_10_FONT_ID, l.rowX + 8, ty,
                      renderer.truncatedText(UI_10_FONT_ID, left, l.rowW - vw - 32).c_str());
    renderer.drawText(UI_10_FONT_ID, l.rowX + l.rowW - 8 - vw, ty, value, true, EpdFontFamily::BOLD);
    renderer.drawLine(l.rowX, y + l.rowH - 1, l.rowX + l.rowW - 1, y + l.rowH - 1, true);
  };
  if (isCustom()) {
    if (custom.empty()) {
      vaachak::paragraph(renderer, UI_10_FONT_ID, l.rowX, l.rowY + 8, l.rowW, tr(STR_VK_NO_CUSTOM_UNITS), 4);
    }
    for (int i = 0; i < static_cast<int>(custom.size()) && i < l.rows; ++i) {
      const auto& u = custom[i];
      char left[48];
      if (u.to.empty()) {
        std::snprintf(left, sizeof(left), "%s", u.from.c_str());
      } else {
        std::snprintf(left, sizeof(left), "%s to %s", u.from.c_str(), u.to.c_str());
      }
      resultRow(i, left, units::format(v * u.factor).c_str());
    }
  } else {
    const auto& c = units::kCategories[cat];
    int n = 0;
    for (int u = 0; u < c.count && n < l.rows; ++u) {
      if (u == from) continue;
      resultRow(n++, c.units[u].name, units::format(units::convert(c, from, u, v)).c_str());
    }
  }

  for (int r = 0; r < 4; ++r) {
    for (int k = 0; k < 4; ++k) {
      if (skipKey(r, k)) continue;
      const char ch = kKeys[r][k];
      const char digit[2] = {ch, 0};
      const char* label = keyLabel(ch);
      vaachak::button(renderer, l.keys[r][k], label ? label : digit, false, label ? UI_10_FONT_ID : UI_12_FONT_ID);
    }
  }

  vaachak::drawHints(renderer, mappedInput, nullptr);
  renderer.displayBuffer();
}
