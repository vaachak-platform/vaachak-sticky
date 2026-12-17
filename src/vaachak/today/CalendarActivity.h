#pragma once
// Productivity screens from Vaachak OS: a month calendar with the SD card's
// events, the day's Panchang, and the weekday mantra. They read the same
// /VAACHAK/APPS files as the X4 and as Today.

#include <vector>

#include "TodayCore.h"
#include "activities/Activity.h"
#include "vaachak/VaachakScreen.h"

namespace vaachak {

// Steps a date by whole days, across month and year ends.
today::Date addDays(today::Date d, int days);
int daysInMonth(int year, int month);

class CalendarActivity final : public Activity {
 public:
  CalendarActivity(GfxRenderer& renderer, MappedInputManager& mappedInput)
      : Activity("VaachakCalendar", renderer, mappedInput) {}
  void onEnter() override;
  void loop() override;
  void render(RenderLock&&) override;

 private:
  struct Grid {
    int x = 0, y = 0, cellW = 0, cellH = 0, headH = 0;
  };
  // Events held for the shown month; a month of holiday files fits easily.
  static constexpr size_t kMaxMonthEvents = 48;

  today::Date today{};
  today::Date cursor{};  // the selected day; its month is the one shown
  bool hasDate = false;
  std::vector<today::Event> monthEvents;

  Grid grid() const;
  void loadMonth();
  void moveTo(today::Date d);
  bool hasEvent(int day) const;
};

class PanchangActivity final : public Activity {
 public:
  PanchangActivity(GfxRenderer& renderer, MappedInputManager& mappedInput)
      : Activity("VaachakPanchang", renderer, mappedInput) {}
  void onEnter() override;
  void loop() override;
  void render(RenderLock&&) override;

 private:
  today::Date day{};
  bool hasDate = false;
  bool found = false;
  today::Panchang entry;
  today::Mantra dayMantra;
  void load();
};

class MantraActivity final : public Activity {
 public:
  MantraActivity(GfxRenderer& renderer, MappedInputManager& mappedInput)
      : Activity("VaachakMantra", renderer, mappedInput) {}
  void onEnter() override;
  void loop() override;
  void render(RenderLock&&) override;

 private:
  int weekday = 0;  // shown day, 0 = Sunday
  int todayWeekday = 0;
  today::Mantra mantra;
  void load();
};

}  // namespace vaachak
