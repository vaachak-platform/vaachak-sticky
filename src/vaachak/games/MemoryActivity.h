#pragma once
// Memory Cards: turn two cards at a time and keep the pairs that match.
// Grids 3x4, 4x4 and 5x5. Two odd cards stay up until the next tap.
// Buttons: arrows move the cursor, Confirm turns the card.

#include "activities/Activity.h"
#include "memory/memory_rules.h"
#include "vaachak/VaachakScreen.h"

class MemoryActivity final : public Activity {
 public:
  MemoryActivity(GfxRenderer& renderer, MappedInputManager& mappedInput) : Activity("Memory", renderer, mappedInput) {}
  void onEnter() override;
  void loop() override;
  void render(RenderLock&&) override;

 private:
  struct Layout {
    vaachak::Box status;
    vaachak::Box cards[mp::MAXC];
    vaachak::Box size, newGame;
  };
  mp::Game game{};
  int size = 1;
  int cursor = 0;
  uint32_t rng = 0;

  Layout layout() const;
  void newGame();
  void tapCard(int k);
};
