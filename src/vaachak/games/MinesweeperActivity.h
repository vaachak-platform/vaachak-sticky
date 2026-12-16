#pragma once
// Minesweeper: eight by ten with ten mines; the first dig is always safe.
// Dig mode opens a cell (or chords a satisfied number); Flag mode plants or
// lifts a flag. Buttons: arrows move the cursor, Confirm digs, Page flags.

#include "activities/Activity.h"
#include "minesweeper/MinesweeperCore.h"
#include "vaachak/VaachakScreen.h"

class MinesweeperActivity final : public Activity {
 public:
  MinesweeperActivity(GfxRenderer& renderer, MappedInputManager& mappedInput)
      : Activity("Minesweeper", renderer, mappedInput) {}
  void onEnter() override;
  void loop() override;
  void render(RenderLock&&) override;

 private:
  struct Layout {
    vaachak::Box board;
    int cell = 0;
    vaachak::Box status, dig, flag, newGame;
  };
  minesweeper::Game game{};
  int cursorC = 0, cursorR = 0;
  bool flagMode = false;

  Layout layout() const;
  void newGame();
  void act(int column, int row, bool flag);
};
