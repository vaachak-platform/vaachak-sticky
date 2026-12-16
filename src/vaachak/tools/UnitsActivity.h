#pragma once
// Unit Converter, the Sticky's version of the Vaachak OS X4 tool. Tap a
// category, type a value on the keypad, and every other unit of the category
// shows the converted value; tap one of them to convert from it instead.
// "Mine" lists the rows of /VAACHAK/APPS/UNITS/UNITS.TXT ("cm_to_in|0.3937").
// Buttons: Up/Down change the category, Left/Right the unit typed in.

#include <vector>

#include "UnitsCore.h"
#include "activities/Activity.h"
#include "vaachak/VaachakScreen.h"

class UnitsActivity final : public Activity {
 public:
  UnitsActivity(GfxRenderer& renderer, MappedInputManager& mappedInput) : Activity("Units", renderer, mappedInput) {}
  void onEnter() override;
  void loop() override;
  void render(RenderLock&&) override;

 private:
  static constexpr int kChipCount = units::kBuiltinCount + 1;
  struct Layout {
    vaachak::Box chips[kChipCount];
    vaachak::Box value;
    int rowY = 0, rowH = 0, rows = 0, rowX = 0, rowW = 0;
    vaachak::Box keys[4][4];
  };
  std::vector<units::Custom> custom;
  units::Entry entry;
  int cat = 0;
  int from = 0;

  Layout layout() const;
  bool isCustom() const { return cat >= units::kBuiltinCount; }
  void selectCategory(int index);
};
