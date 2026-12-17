#include "CalendarActivity.h"

#include <HalStorage.h>
#include <strings.h>

#include <algorithm>
#include <cstdio>
#include <string>

#include "PanchangLookup.h"
#include "vaachak/common/SdText.h"

namespace vaachak {

namespace {
constexpr const char* kMonths[] = {"January", "February", "March",     "April",   "May",      "June",
                                   "July",    "August",   "September", "October", "November", "December"};
constexpr const char* kWeekShort[] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};

// Weekday names, deities and short mantras from Vaachak OS (apps/home.rs).
constexpr const char* kMantraTitles[] = {"Sunday - Ravivar",    "Monday - Somvar",    "Tuesday - Mangalvar",
                                         "Wednesday - Budhvar", "Thursday - Guruvar", "Friday - Shukravar",
                                         "Saturday - Shanivar"};
constexpr const char* kDedications[] = {"Dedicated to Surya Dev",
                                        "Dedicated to Lord Shiva",
                                        "Dedicated to Lord Hanuman and Lord Ganesha",
                                        "Dedicated to Lord Ganesha and Lord Krishna",
                                        "Dedicated to Lord Vishnu and Brihaspati",
                                        "Dedicated to Goddess Lakshmi and Devi",
                                        "Dedicated to Lord Shani"};
constexpr const char* kDayMantras[] = {"Om Suryaya Namah",
                                       "Om Namah Shivaya",
                                       "Om Hanumate Namah",
                                       "Om Gam Ganapataye Namah",
                                       "Om Namo Bhagavate Vasudevaya",
                                       "Om Shreem Mahalakshmyai Namah",
                                       "Om Shanaishcharaya Namah"};

// The weekday's mantra: MANTRAS.TXT on the card when it has the day, else Vaachak OS's built-in line.
today::Mantra mantraForDay(int wd) {
  today::Mantra m;
  if (!today::mantraFor(readLines(today::kMantraPath), wd, m)) m = today::Mantra{kDayMantras[wd % 7], ""};
  return m;
}

bool endsWithTxt(const String& name) {
  const size_t n = name.length();
  return n > 4 && strcasecmp(name.c_str() + n - 4, ".TXT") == 0;
}

void dateLine(char* out, size_t size, const today::Date& d) {
  std::snprintf(out, size, "%s, %d %s %d", today::weekdayName(today::weekday(d)), d.day, kMonths[(d.month - 1) % 12],
                d.year);
}

// A 2px note box with a SemiBold first line and wrapped text; returns the y below it.
int noteBox(const GfxRenderer& r, const Box& area, int y, const char* head, const char* text, int maxLines) {
  constexpr int pad = 12;
  const int w = area.w - 2 * pad;
  const auto lines = r.wrappedText(UI_10_FONT_ID, text, w, maxLines);
  const int headH = r.getLineHeight(UI_12_FONT_ID);
  const int h = 2 * pad + headH + 4 + static_cast<int>(lines.size()) * r.getLineHeight(UI_10_FONT_ID);
  r.drawRect(area.x, y, area.w, h, 2, true);
  int ty = y + pad;
  const std::string fitted = r.truncatedText(UI_12_FONT_ID, head, w, EpdFontFamily::BOLD);
  r.drawText(UI_12_FONT_ID, area.x + pad, ty, fitted.c_str(), true, EpdFontFamily::BOLD);
  ty += headH + 4;
  for (const auto& line : lines) {
    r.drawText(UI_10_FONT_ID, area.x + pad, ty, line.c_str(), true);
    ty += r.getLineHeight(UI_10_FONT_ID);
  }
  return y + h;
}

// Label on the left, value SemiBold on the right, hairline under.
int infoRow(const GfxRenderer& r, const Box& area, int y, const char* label, const char* value) {
  const int h = r.getLineHeight(UI_12_FONT_ID) + 14;
  const int ty = y + (h - r.getLineHeight(UI_12_FONT_ID)) / 2;
  r.drawText(UI_12_FONT_ID, area.x + 4, ty, label, true);
  const int labelW = r.getTextWidth(UI_12_FONT_ID, label) + 24;
  const std::string v = r.truncatedText(UI_12_FONT_ID, value, area.w - labelW - 8, EpdFontFamily::BOLD);
  const int vw = r.getTextWidth(UI_12_FONT_ID, v.c_str(), EpdFontFamily::BOLD);
  r.drawText(UI_12_FONT_ID, area.x + area.w - 4 - vw, ty, v.c_str(), true, EpdFontFamily::BOLD);
  r.drawLine(area.x, y + h - 1, area.x + area.w - 1, y + h - 1, true);
  return y + h;
}

// Prev/next for the day or month screens: buttons, swipes, or a tap on either side of the body.
int stepRequested(const MappedInputManager& input, const GfxRenderer& renderer, bool allowTap) {
  using B = MappedInputManager::Button;
  if (input.wasPressed(B::Left) || input.wasPressed(B::Up)) return -1;
  if (input.wasPressed(B::Right) || input.wasPressed(B::Down)) return 1;
  switch (input.wasSwipe()) {
    case MappedInputManager::SwipeDir::Left:
      return 1;
    case MappedInputManager::SwipeDir::Right:
      return -1;
    default:
      break;
  }
  int x = 0, y = 0;
  if (allowTap && input.wasScreenTapped(x, y) && y > chrome(renderer).bodyTop) {
    return x < renderer.getScreenWidth() / 2 ? -1 : 1;
  }
  return 0;
}
}  // namespace

int daysInMonth(const int year, const int month) {
  static constexpr int kDays[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  const bool leap = (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
  return month == 2 && leap ? 29 : kDays[(month - 1) % 12];
}

today::Date addDays(today::Date d, int days) {
  while (days > 0) {
    if (++d.day > daysInMonth(d.year, d.month)) {
      d.day = 1;
      if (++d.month > 12) {
        d.month = 1;
        ++d.year;
      }
    }
    --days;
  }
  while (days < 0) {
    if (--d.day < 1) {
      if (--d.month < 1) {
        d.month = 12;
        --d.year;
      }
      d.day = daysInMonth(d.year, d.month);
    }
    ++days;
  }
  return d;
}

// ---------------------------------------------------------------- Calendar

void CalendarActivity::onEnter() {
  Activity::onEnter();
  hasDate = localDate(today.year, today.month, today.day);
  cursor = today;
  loadMonth();
  requestUpdate();
}

void CalendarActivity::loadMonth() {
  monthEvents.clear();
  monthEvents.reserve(16);
  const today::Date first{cursor.year, cursor.month, 1};
  for (const auto& name : Storage.listFiles(today::kCalendarDir, 32)) {
    if (!endsWithTxt(name)) continue;
    const std::string file = std::string(today::kCalendarDir) + "/" + name.c_str();
    for (const auto& line : readLines(file.c_str())) {
      if (today::comment(line)) continue;
      const auto f = today::fields(line);
      today::Event e;
      if (f.size() < 2 || !today::parseDate(f[0], e.date)) continue;
      if (e.date.year != first.year || e.date.month != first.month) continue;
      if (f.size() >= 4) {
        e.category = f[1];
        e.title = f[2];
        e.detail = f[3];
      } else {
        e.title = f[1];
        e.detail = f.size() >= 3 ? f[2] : "";
      }
      if (monthEvents.size() < kMaxMonthEvents) monthEvents.push_back(std::move(e));
    }
  }
  std::stable_sort(monthEvents.begin(), monthEvents.end(),
                   [](const today::Event& a, const today::Event& b) { return a.date.key() < b.date.key(); });
}

void CalendarActivity::moveTo(const today::Date d) {
  const bool newMonth = d.month != cursor.month || d.year != cursor.year;
  cursor = d;
  if (newMonth) loadMonth();
  requestUpdate();
}

bool CalendarActivity::hasEvent(const int day) const {
  return std::any_of(monthEvents.begin(), monthEvents.end(),
                     [day](const today::Event& e) { return e.date.day == day; });
}

CalendarActivity::Grid CalendarActivity::grid() const {
  const Chrome c = chrome(renderer);
  Grid g;
  g.x = c.left;
  g.cellW = c.width / 7;
  g.headH = renderer.getLineHeight(SMALL_FONT_ID) + 8;
  g.y = c.bodyTop + renderer.getLineHeight(UI_12_FONT_ID) + 10;
  g.cellH = renderer.getLineHeight(UI_12_FONT_ID) + 14;
  return g;
}

void CalendarActivity::loop() {
  using B = MappedInputManager::Button;
  if (backRequested(mappedInput, renderer)) {
    finish();
    return;
  }
  // Buttons step a day (Left/Right) or a week (Up/Down); swipes turn the month.
  if (mappedInput.wasPressed(B::Left) || mappedInput.wasPressed(B::Right)) {
    moveTo(addDays(cursor, mappedInput.wasPressed(B::Left) ? -1 : 1));
    return;
  }
  if (mappedInput.wasPressed(B::Up) || mappedInput.wasPressed(B::Down)) {
    moveTo(addDays(cursor, mappedInput.wasPressed(B::Up) ? -7 : 7));
    return;
  }
  const auto swipe = mappedInput.wasSwipe();
  if (swipe == MappedInputManager::SwipeDir::Left || swipe == MappedInputManager::SwipeDir::Right) {
    today::Date d{cursor.year, cursor.month + (swipe == MappedInputManager::SwipeDir::Left ? 1 : -1), 1};
    if (d.month > 12) d = {d.year + 1, 1, 1};
    if (d.month < 1) d = {d.year - 1, 12, 1};
    moveTo(d);
    return;
  }
  int x = 0, y = 0;
  if (!mappedInput.wasScreenTapped(x, y)) return;
  const Grid g = grid();
  const Chrome c = chrome(renderer);
  // The month title row: its left and right thirds turn the month.
  if (y >= c.bodyTop && y < g.y) {
    if (x < g.x + 7 * g.cellW / 3 || x > g.x + 7 * g.cellW * 2 / 3) {
      const int dir = x < g.x + 7 * g.cellW / 2 ? -1 : 1;
      today::Date d{cursor.year, cursor.month + dir, 1};
      if (d.month > 12) d = {d.year + 1, 1, 1};
      if (d.month < 1) d = {d.year - 1, 12, 1};
      moveTo(d);
    }
    return;
  }
  const int gy = y - g.y - g.headH;
  if (gy < 0 || x < g.x || x >= g.x + 7 * g.cellW) return;
  const int col = (x - g.x) / g.cellW;
  const int row = gy / g.cellH;
  const int lead = today::weekday(today::Date{cursor.year, cursor.month, 1});
  const int day = row * 7 + col - lead + 1;
  if (row < 6 && day >= 1 && day <= daysInMonth(cursor.year, cursor.month)) {
    moveTo(today::Date{cursor.year, cursor.month, day});
  }
}

void CalendarActivity::render(RenderLock&&) {
  renderer.clearScreen();
  drawHeader(renderer, mappedInput, tr(STR_VK_CALENDAR));
  const Chrome c = chrome(renderer);
  const Grid g = grid();

  char title[32];
  std::snprintf(title, sizeof(title), "%s %d", kMonths[(cursor.month - 1) % 12], cursor.year);
  centeredIn(renderer, UI_12_FONT_ID, Box{c.left, c.bodyTop, c.width, renderer.getLineHeight(UI_12_FONT_ID)}, title,
             true, EpdFontFamily::BOLD);
  renderer.drawText(UI_12_FONT_ID, c.left + 4, c.bodyTop, "<", true, EpdFontFamily::BOLD);
  const int gtw = renderer.getTextWidth(UI_12_FONT_ID, ">", EpdFontFamily::BOLD);
  renderer.drawText(UI_12_FONT_ID, c.left + c.width - 4 - gtw, c.bodyTop, ">", true, EpdFontFamily::BOLD);

  for (int i = 0; i < 7; ++i) {
    centeredIn(renderer, SMALL_FONT_ID, Box{g.x + i * g.cellW, g.y, g.cellW, g.headH}, kWeekShort[i]);
  }
  const int lead = today::weekday(today::Date{cursor.year, cursor.month, 1});
  const int days = daysInMonth(cursor.year, cursor.month);
  for (int day = 1; day <= days; ++day) {
    const int slot = lead + day - 1;
    const Box cell{g.x + (slot % 7) * g.cellW + 2, g.y + g.headH + (slot / 7) * g.cellH + 2, g.cellW - 4, g.cellH - 4};
    const bool isToday = hasDate && day == today.day && cursor.month == today.month && cursor.year == today.year;
    const bool isCursor = day == cursor.day;
    if (isToday) {
      renderer.fillRect(cell.x, cell.y, cell.w, cell.h, true);
    } else if (isCursor) {
      renderer.drawRect(cell.x, cell.y, cell.w, cell.h, 2, true);
    }
    char num[4];
    std::snprintf(num, sizeof(num), "%d", day);
    centeredIn(renderer, UI_10_FONT_ID, cell, num, !isToday, isCursor ? EpdFontFamily::BOLD : EpdFontFamily::REGULAR);
    if (hasEvent(day)) {
      // A short bar under the number marks a day with events.
      renderer.fillRect(cell.cx() - 6, cell.bottom() - 5, 12, 2, !isToday);
    }
  }

  int y = g.y + g.headH + 6 * g.cellH + 12;
  char head[48];
  std::snprintf(head, sizeof(head), "%s %d %s", kWeekShort[today::weekday(cursor)], cursor.day,
                kMonths[(cursor.month - 1) % 12]);
  y = sectionLabel(renderer, c.left, y, head);
  const int lineH = renderer.getLineHeight(UI_10_FONT_ID);
  const int smallH = renderer.getLineHeight(SMALL_FONT_ID);
  // The selected day's events first, then the rest of the month after it.
  for (int pass = 0; pass < 2; ++pass) {
    if (pass == 1) {
      if (y + smallH + lineH > c.bodyBottom) break;
      y += 6;
      y = sectionLabel(renderer, c.left, y, tr(STR_VK_LATER_THIS_MONTH));
    }
    int inPass = 0;
    for (const auto& e : monthEvents) {
      const bool match = pass == 0 ? e.date.day == cursor.day : e.date.day > cursor.day;
      if (!match) continue;
      if (y + lineH > c.bodyBottom) break;
      char line[160];
      if (pass == 0) {
        std::snprintf(line, sizeof(line), "%s%s%s", e.title.c_str(), e.detail.empty() ? "" : " - ", e.detail.c_str());
      } else {
        std::snprintf(line, sizeof(line), "%d %s  %s", e.date.day, kWeekShort[today::weekday(e.date)], e.title.c_str());
      }
      const std::string fitted = renderer.truncatedText(UI_10_FONT_ID, line, c.width);
      renderer.drawText(UI_10_FONT_ID, c.left, y, fitted.c_str(), true);
      y += lineH + 2;
      ++inPass;
    }
    if (pass == 0 && inPass == 0) {
      renderer.drawText(UI_10_FONT_ID, c.left, y, tr(STR_VK_NO_EVENTS_DAY), true);
      y += lineH + 2;
    }
  }
  drawHints(renderer, mappedInput, nullptr, tr(STR_DIR_LEFT), tr(STR_DIR_RIGHT));
  renderer.displayBuffer();
}

// ---------------------------------------------------------------- Panchang

void PanchangActivity::onEnter() {
  Activity::onEnter();
  hasDate = localDate(day.year, day.month, day.day);
  load();
  requestUpdate();
}

void PanchangActivity::load() {
  entry = today::Panchang{};
  found = findPanchang(day, entry);
  dayMantra = mantraForDay(today::weekday(day));
}

void PanchangActivity::loop() {
  if (backRequested(mappedInput, renderer)) {
    finish();
    return;
  }
  if (const int step = stepRequested(mappedInput, renderer, true)) {
    day = addDays(day, step);
    load();
    requestUpdate();
  }
}

void PanchangActivity::render(RenderLock&&) {
  renderer.clearScreen();
  drawHeader(renderer, mappedInput, tr(STR_VK_PANCHANG));
  const Chrome c = chrome(renderer);
  const Box area{c.left, c.bodyTop, c.width, c.bodyBottom - c.bodyTop};
  char line[96];
  dateLine(line, sizeof(line), day);
  int y = sectionLabel(renderer, c.left, c.bodyTop, hasDate ? line : tr(STR_VK_SET_CLOCK));
  y += 4;
  if (found) {
    y = infoRow(renderer, area, y, tr(STR_VK_TITHI), entry.tithi.c_str());
    if (!entry.nakshatra.empty()) y = infoRow(renderer, area, y, tr(STR_VK_NAKSHATRA), entry.nakshatra.c_str());
    y += 14;
    if (!entry.note.empty()) y = noteBox(renderer, area, y, tr(STR_VK_TODAY_NOTE), entry.note.c_str(), 6);
  } else {
    y = noteBox(renderer, area, y, tr(STR_VK_NO_PANCHANG_TITLE), tr(STR_VK_NO_PANCHANG), 4);
  }
  y += 14;
  const int wd = today::weekday(day);
  noteBox(renderer, area, y, kMantraTitles[wd], dayMantra.mantra.c_str(), 2);
  renderer.drawText(SMALL_FONT_ID, c.left, c.bodyBottom - renderer.getLineHeight(SMALL_FONT_ID),
                    tr(STR_VK_DAY_STEP_HINT), true);
  drawHints(renderer, mappedInput, nullptr, tr(STR_DIR_LEFT), tr(STR_DIR_RIGHT));
  renderer.displayBuffer();
}

// ---------------------------------------------------------------- Mantra

void MantraActivity::onEnter() {
  Activity::onEnter();
  today::Date d;
  localDate(d.year, d.month, d.day);
  todayWeekday = today::weekday(d);
  weekday = todayWeekday;
  load();
  requestUpdate();
}

void MantraActivity::load() { mantra = mantraForDay(weekday); }

void MantraActivity::loop() {
  if (backRequested(mappedInput, renderer)) {
    finish();
    return;
  }
  if (const int step = stepRequested(mappedInput, renderer, true)) {
    weekday = (weekday + step + 7) % 7;
    load();
    requestUpdate();
  }
}

void MantraActivity::render(RenderLock&&) {
  renderer.clearScreen();
  drawHeader(renderer, mappedInput, tr(STR_VK_DAILY_MANTRA_TITLE),
             weekday == todayWeekday ? tr(STR_VK_TODAY) : nullptr);
  const Chrome c = chrome(renderer);
  const Box area{c.left, c.bodyTop, c.width, c.bodyBottom - c.bodyTop};
  int y = sectionLabel(renderer, c.left, c.bodyTop, kMantraTitles[weekday]);
  renderer.drawText(UI_10_FONT_ID, c.left, y, kDedications[weekday], true);
  y += renderer.getLineHeight(UI_10_FONT_ID) + 16;

  // The mantra, large and centred in a heavy box.
  const int titleH = renderer.getLineHeight(UI_12_FONT_ID);
  const auto lines = renderer.wrappedText(UI_12_FONT_ID, mantra.mantra.c_str(), c.width - 32, 2, EpdFontFamily::BOLD);
  const int boxH = 40 + static_cast<int>(lines.size()) * titleH;
  renderer.fillRect(c.left, y, c.width, boxH, true);
  int ty = y + 20;
  for (const auto& l : lines) {
    centeredIn(renderer, UI_12_FONT_ID, Box{c.left, ty, c.width, titleH}, l.c_str(), false, EpdFontFamily::BOLD);
    ty += titleH;
  }
  y += boxH + 16;
  if (!mantra.meaning.empty()) y = noteBox(renderer, area, y, tr(STR_VK_MEANING), mantra.meaning.c_str(), 4);

  // Week strip: the shown day filled, today outlined.
  y += 16;
  const int cellW = c.width / 7;
  const int cellH = renderer.getLineHeight(SMALL_FONT_ID) + 14;
  for (int i = 0; i < 7; ++i) {
    const Box cell{c.left + i * cellW + 2, y, cellW - 4, cellH};
    if (i == weekday) {
      renderer.fillRect(cell.x, cell.y, cell.w, cell.h, true);
    } else if (i == todayWeekday) {
      renderer.drawRect(cell.x, cell.y, cell.w, cell.h, 2, true);
    }
    centeredIn(renderer, SMALL_FONT_ID, cell, kWeekShort[i], i != weekday,
               i == weekday ? EpdFontFamily::BOLD : EpdFontFamily::REGULAR);
  }
  renderer.drawText(SMALL_FONT_ID, c.left, c.bodyBottom - renderer.getLineHeight(SMALL_FONT_ID),
                    tr(STR_VK_DAY_STEP_HINT), true);
  drawHints(renderer, mappedInput, nullptr, tr(STR_DIR_LEFT), tr(STR_DIR_RIGHT));
  renderer.displayBuffer();
}

}  // namespace vaachak
