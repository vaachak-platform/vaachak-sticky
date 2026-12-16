#pragma once
#include <memory>
#include <string>
#include <vector>

#include "../ui/ToyboxScreen.h"
#include "TodayCore.h"
#include "activities/Activity.h"

// Today: the day's mantra, its Panchang entry and the next calendar events,
// from the same /VAACHAK/APPS files Vaachak OS reads on the X4.
class TodayActivity final : public Activity {
 public:
  TodayActivity(GfxRenderer& r, MappedInputManager& i) : Activity("Today", r, i) {}
  static std::unique_ptr<Activity> create(GfxRenderer& r, MappedInputManager& i);
  void onEnter() override;
  void loop() override;
  bool drawsOwnStationeryFrame() const override;
  void render(RenderLock&&) override;

 private:
  void load();
  today::Date date;
  bool hasDate = false;
  today::Mantra mantra;
  bool hasPanchang = false;
  today::Panchang panchang;
  std::vector<today::Event> events;
  toybox::Interactions interactions;
};
