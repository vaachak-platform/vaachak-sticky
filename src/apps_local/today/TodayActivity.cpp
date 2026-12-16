#include "TodayActivity.h"

#include <BoardConfig.h>
#include <HalClock.h>
#include <HalStorage.h>

#include <cstdio>
#include <ctime>

#include "../ui/Dashboard.h"
#include "../ui/GameFrontDoor.h"
#include "../ui/PixelMenuTheme.h"
#include "MappedInputManager.h"
#include "hellosticky/stationery_shell.h"

namespace fui = freeink::ui;

namespace {
constexpr size_t kFileCap = 64 * 1024;

std::vector<std::string> readLines(const std::string& path) {
  std::vector<std::string> lines;
  std::string text;
  if (!Storage.exists(path.c_str()) || !Storage.readFileToString("TODAY", path, kFileCap, text)) return lines;
  size_t start = 0;
  while (start <= text.size()) {
    size_t end = text.find('\n', start);
    if (end == std::string::npos) end = text.size();
    lines.push_back(text.substr(start, end - start));
    start = end + 1;
  }
  return lines;
}

bool endsWithTxt(const String& name) {
  return name.length() > 4 && name.substring(name.length() - 4).equalsIgnoreCase(".TXT");
}
}  // namespace

std::unique_ptr<Activity> TodayActivity::create(GfxRenderer& r, MappedInputManager& i) {
  return std::make_unique<TodayActivity>(r, i);
}

void TodayActivity::onEnter() {
  Activity::onEnter();
  toybox::ensureFonts(renderer);
  load();
  requestUpdate();
}

void TodayActivity::load() {
  struct tm now{};
  hasDate = halClock.localTime(now) && now.tm_year >= 120;
  if (hasDate) {
    date = {now.tm_year + 1900, now.tm_mon + 1, now.tm_mday};
  } else {
    date = {2026, 1, 1};
  }
  const int wd = today::weekday(date);
  if (!today::mantraFor(readLines(today::kMantraPath), wd, mantra)) mantra = today::builtinMantra(wd);

  char path[64];
  std::snprintf(path, sizeof(path), "%s/Y%04d.TXT", today::kPanchangDir, date.year);
  hasPanchang = today::panchangFor(readLines(path), date, panchang);

  events.clear();
  for (const auto& name : Storage.listFiles(today::kCalendarDir, 32)) {
    if (!endsWithTxt(name)) continue;
    const std::string file = std::string(today::kCalendarDir) + "/" + name.c_str();
    today::addEvents(readLines(file), date, events);
  }
}

void TodayActivity::loop() {
  if (mappedInput.wasReleased(MappedInputManager::Button::Back) ||
      mappedInput.wasReleased(MappedInputManager::Button::Confirm)) {
    finish();
  }
}

bool TodayActivity::drawsOwnStationeryFrame() const { return BoardConfig::isSticky(); }

void TodayActivity::render(RenderLock&&) {
  renderer.clearScreen();
  auto target = toybox::makeTarget(renderer);
  pixelui::bindFonts(target, renderer);
  const fui::InputSnapshot input{};
  toybox::Frame frame(target, target.deviceContext(), input, interactions, nullptr, toybox::headerStatus(renderer));
  toybox::Screen screen(frame);
  if (BoardConfig::isSticky()) {
    pixelui::begin(screen);
    hellosticky::stationery::mappedCompactHeader(renderer, "Today");
  } else {
    frontdoor::begin(screen, "Today");
  }
  const auto b = screen.body();
  int y = b.y;
  char line[160];

  // Date
  if (hasDate) {
    static constexpr const char* months[] = {"January", "February", "March",     "April",   "May",      "June",
                                             "July",    "August",   "September", "October", "November", "December"};
    std::snprintf(line, sizeof(line), "%s, %d %s %d", today::weekdayName(today::weekday(date)), date.day,
                  months[date.month - 1], date.year);
  } else {
    std::snprintf(line, sizeof(line), "Set the clock to see today's entries");
  }
  dashboard::text(screen, fui::makeRect(b.x, y, b.width, 30), line, pixelui::kBody, fui::TextAlign::Left);
  y += 40;

  // Mantra
  auto card = fui::makeRect(b.x, y, b.width, 128);
  dashboard::frame(screen, card);
  dashboard::text(screen, fui::makeRect(card.x + 12, card.y + 8, card.width - 24, 24), "DAILY MANTRA", pixelui::kSmall,
                  fui::TextAlign::Left);
  dashboard::text(screen, fui::makeRect(card.x + 12, card.y + 36, card.width - 24, 36), mantra.mantra.c_str(),
                  pixelui::kTitle, fui::TextAlign::Center);
  dashboard::prose(screen, fui::makeRect(card.x + 12, card.y + 80, card.width - 24, 40), mantra.meaning.c_str(),
                   fui::TextAlign::Center, 2);
  y = card.bottom() + 14;

  // Panchang
  card = fui::makeRect(b.x, y, b.width, 112);
  dashboard::frame(screen, card);
  dashboard::text(screen, fui::makeRect(card.x + 12, card.y + 8, card.width - 24, 24), "PANCHANG", pixelui::kSmall,
                  fui::TextAlign::Left);
  if (hasPanchang) {
    std::snprintf(line, sizeof(line), "%s  ·  %s", panchang.tithi.c_str(), panchang.nakshatra.c_str());
    dashboard::text(screen, fui::makeRect(card.x + 12, card.y + 36, card.width - 24, 30), line, pixelui::kBody,
                    fui::TextAlign::Left);
    dashboard::prose(screen, fui::makeRect(card.x + 12, card.y + 70, card.width - 24, 36), panchang.note.c_str(),
                     fui::TextAlign::Left, 1);
  } else {
    dashboard::prose(screen, fui::makeRect(card.x + 12, card.y + 40, card.width - 24, 60),
                     "No entry for today. Add the year's file to /VAACHAK/APPS/PANCHANG/DATA.", fui::TextAlign::Left,
                     2);
  }
  y = card.bottom() + 14;

  // Calendar
  dashboard::text(screen, fui::makeRect(b.x, y, b.width, 24), "COMING UP", pixelui::kSmall, fui::TextAlign::Left);
  y += 30;
  if (events.empty()) {
    dashboard::prose(screen, fui::makeRect(b.x, y, b.width, 60),
                     "No upcoming events. Calendar files go in /VAACHAK/APPS/CALENDAR.", fui::TextAlign::Left, 2);
  }
  const int rowH = 52;
  for (const auto& e : events) {
    if (y + rowH > b.bottom()) break;
    char when[16];
    std::snprintf(when, sizeof(when), "%02d/%02d", e.date.day, e.date.month);
    dashboard::text(screen, fui::makeRect(b.x, y, 70, 26), when, pixelui::kBody, fui::TextAlign::Left);
    dashboard::text(screen, fui::makeRect(b.x + 76, y, b.width - 76, 26), e.title.c_str(), pixelui::kBody,
                    fui::TextAlign::Left);
    const std::string sub = e.category.empty() ? e.detail : (e.detail.empty() ? e.category : e.category + " · " + e.detail);
    dashboard::text(screen, fui::makeRect(b.x + 76, y + 26, b.width - 76, 22), sub.c_str(), pixelui::kSmall,
                    fui::TextAlign::Left);
    y += rowH;
  }
  toybox::reportOverflow(interactions, "Today", &renderer);
  renderer.displayBuffer();
}
