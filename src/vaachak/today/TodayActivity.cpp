#include "TodayActivity.h"

#include <HalStorage.h>
#include <strings.h>

#include <cstdio>
#include <string>

#include "vaachak/VaachakScreen.h"
#include "vaachak/common/SdText.h"

namespace {
bool endsWithTxt(const String& name) {
  const size_t n = name.length();
  return n > 4 && strcasecmp(name.c_str() + n - 4, ".TXT") == 0;
}

constexpr const char* kMonths[] = {"January", "February", "March",     "April",   "May",      "June",
                                   "July",    "August",   "September", "October", "November", "December"};
}  // namespace

void TodayActivity::onEnter() {
  Activity::onEnter();
  hasDate = vaachak::localDate(date.year, date.month, date.day);
  const int wd = today::weekday(date);
  if (!today::mantraFor(vaachak::readLines(today::kMantraPath), wd, mantra)) mantra = today::builtinMantra(wd);

  char path[64];
  std::snprintf(path, sizeof(path), "%s/Y%04d.TXT", today::kPanchangDir, date.year);
  hasPanchang = today::panchangFor(vaachak::readLines(path), date, panchang);

  events.clear();
  events.reserve(today::kMaxEvents);
  for (const auto& name : Storage.listFiles(today::kCalendarDir, 32)) {
    if (!endsWithTxt(name)) continue;
    const std::string file = std::string(today::kCalendarDir) + "/" + name.c_str();
    today::addEvents(vaachak::readLines(file.c_str()), date, events);
  }
  requestUpdate();
}

void TodayActivity::loop() {
  if (vaachak::backRequested(mappedInput, renderer) || mappedInput.wasReleased(MappedInputManager::Button::Confirm)) {
    finish();
  }
}

void TodayActivity::render(RenderLock&&) {
  renderer.clearScreen();
  const auto area = vaachak::drawChrome(renderer, mappedInput, tr(STR_VK_TODAY));
  const auto& b = area.body;
  const int titleH = renderer.getLineHeight(UI_12_FONT_ID);
  const int bodyH = renderer.getLineHeight(UI_10_FONT_ID);
  const int smallH = renderer.getLineHeight(SMALL_FONT_ID);
  int y = b.y;
  char line[160];

  if (hasDate) {
    std::snprintf(line, sizeof(line), "%s, %d %s %d", today::weekdayName(today::weekday(date)), date.day,
                  kMonths[(date.month - 1) % 12], date.year);
  } else {
    std::snprintf(line, sizeof(line), "%s", tr(STR_VK_SET_CLOCK));
  }
  renderer.drawText(UI_12_FONT_ID, b.x, y, line, true, EpdFontFamily::BOLD);
  y += titleH + 12;

  // Mantra card
  const int pad = 12;
  int cardH = smallH + titleH + 2 * bodyH + 3 * pad;
  renderer.drawRoundedRect(b.x, y, b.w, cardH, 2, 8, true);
  int cy = y + pad;
  renderer.drawText(SMALL_FONT_ID, b.x + pad, cy, tr(STR_VK_DAILY_MANTRA), true, EpdFontFamily::BOLD);
  cy += smallH + 4;
  vaachak::centeredIn(renderer, UI_12_FONT_ID, vaachak::Box{b.x, cy, b.w, titleH}, mantra.mantra.c_str(), true,
                      EpdFontFamily::BOLD);
  cy += titleH + 4;
  for (const auto& l : renderer.wrappedText(UI_10_FONT_ID, mantra.meaning.c_str(), b.w - 2 * pad, 2)) {
    vaachak::centeredIn(renderer, UI_10_FONT_ID, vaachak::Box{b.x, cy, b.w, bodyH}, l.c_str());
    cy += bodyH;
  }
  y += cardH + 14;

  // Panchang card
  cardH = smallH + 3 * bodyH + 3 * pad;
  renderer.drawRoundedRect(b.x, y, b.w, cardH, 2, 8, true);
  cy = y + pad;
  renderer.drawText(SMALL_FONT_ID, b.x + pad, cy, tr(STR_VK_PANCHANG), true, EpdFontFamily::BOLD);
  cy += smallH + 4;
  if (hasPanchang) {
    std::snprintf(line, sizeof(line), "%s  -  %s", panchang.tithi.c_str(), panchang.nakshatra.c_str());
    renderer.drawText(UI_10_FONT_ID, b.x + pad, cy, renderer.truncatedText(UI_10_FONT_ID, line, b.w - 2 * pad).c_str(),
                      true, EpdFontFamily::BOLD);
    cy += bodyH + 2;
    vaachak::paragraph(renderer, UI_10_FONT_ID, b.x + pad, cy, b.w - 2 * pad, panchang.note.c_str(), 2);
  } else {
    vaachak::paragraph(renderer, UI_10_FONT_ID, b.x + pad, cy, b.w - 2 * pad, tr(STR_VK_NO_PANCHANG), 3);
  }
  y += cardH + 14;

  // Calendar
  renderer.drawText(SMALL_FONT_ID, b.x, y, tr(STR_VK_COMING_UP), true, EpdFontFamily::BOLD);
  y += smallH + 6;
  if (events.empty()) {
    vaachak::paragraph(renderer, UI_10_FONT_ID, b.x, y, b.w, tr(STR_VK_NO_EVENTS), 3);
  }
  const int rowH = bodyH + smallH + 8;
  const int whenW = renderer.getTextWidth(UI_10_FONT_ID, "00/00 ") + 8;
  for (const auto& e : events) {
    if (y + rowH > b.bottom()) break;
    char when[16];
    std::snprintf(when, sizeof(when), "%02d/%02d", e.date.day, e.date.month);
    renderer.drawText(UI_10_FONT_ID, b.x, y, when, true, EpdFontFamily::BOLD);
    renderer.drawText(UI_10_FONT_ID, b.x + whenW, y,
                      renderer.truncatedText(UI_10_FONT_ID, e.title.c_str(), b.w - whenW).c_str());
    const std::string sub =
        e.category.empty() ? e.detail : (e.detail.empty() ? e.category : e.category + " - " + e.detail);
    renderer.drawText(SMALL_FONT_ID, b.x + whenW, y + bodyH,
                      renderer.truncatedText(SMALL_FONT_ID, sub.c_str(), b.w - whenW).c_str());
    y += rowH;
  }

  vaachak::drawHints(renderer, mappedInput, nullptr, "", "");
  renderer.displayBuffer();
}
