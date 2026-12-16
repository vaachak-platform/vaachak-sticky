#pragma once
// Daily Bhagavad Gita quote: the X4's pick for the day from
// /VAACHAK/APPS/BGQUOTE/QUOTES.TXT (or the built-in five), with Previous and
// Next to read the others.

#include <vector>

#include "GitaCore.h"
#include "activities/Activity.h"
#include "vaachak/VaachakScreen.h"

class GitaActivity final : public Activity {
 public:
  GitaActivity(GfxRenderer& renderer, MappedInputManager& mappedInput) : Activity("Gita", renderer, mappedInput) {}
  void onEnter() override;
  void loop() override;
  void render(RenderLock&&) override;

 private:
  std::vector<gita::Quote> quotes;
  int index = 0;
  vaachak::Box prevBox, nextBox;
  void step(int delta);
};
