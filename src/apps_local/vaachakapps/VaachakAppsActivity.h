// The Vaachak OS X4 tools that HelloStickyOS has no version of: the Unit
// Converter and the daily Gita quote. Both read their data from the same
// /VAACHAK/APPS folders as the X4, so one SD card serves both devices.
#pragma once

#include <memory>

#include "../../activities/Activity.h"

class UnitsActivity {
 public:
  static std::unique_ptr<Activity> create(GfxRenderer& renderer, MappedInputManager& mappedInput);
};

class GitaQuoteActivity {
 public:
  static std::unique_ptr<Activity> create(GfxRenderer& renderer, MappedInputManager& mappedInput);
};
