#pragma once
// Today: the day's mantra, its Panchang entry and the next calendar events,
// from the same /VAACHAK/APPS files Vaachak OS reads on the X4.

#include <vector>

#include "TodayCore.h"
#include "activities/Activity.h"

class TodayActivity final : public Activity {
 public:
  TodayActivity(GfxRenderer& renderer, MappedInputManager& mappedInput) : Activity("Today", renderer, mappedInput) {}
  void onEnter() override;
  void loop() override;
  void render(RenderLock&&) override;

 private:
  today::Date date;
  bool hasDate = false;
  today::Mantra mantra;
  bool hasPanchang = false;
  today::Panchang panchang;
  std::vector<today::Event> events;
};
