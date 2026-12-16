#pragma once
// Sudoku: a generated puzzle at the chosen level, saved to the card so it
// resumes. Tap a digit on the pad to arm it, tap a cell to write it (tap a
// clue to pick its digit up). Notes mode pencils the armed digit instead.
// Buttons: arrows move the cursor, Confirm writes, Page buttons change digit.

#include "activities/Activity.h"
#include "sudoku/SudokuGame.h"
#include "vaachak/VaachakScreen.h"

class SudokuActivity final : public Activity {
 public:
  SudokuActivity(GfxRenderer& renderer, MappedInputManager& mappedInput) : Activity("Sudoku", renderer, mappedInput) {}
  void onEnter() override;
  void onExit() override;
  void loop() override;
  void render(RenderLock&&) override;

 private:
  struct Layout {
    vaachak::Box board;
    int cell = 0;
    vaachak::Box pad[sudoku::kSize];
    vaachak::Box notes, erase, undo, hint, level, newGame;
  };
  sudoku::Game game;
  sudoku::Workspace work{};  // generator scratch, about 1.1 KB; lives with the activity
  sudoku::Level level = sudoku::Level::Easy;
  int cursor = 40;
  bool notesMode = false;
  bool dirty = false;

  Layout layout() const;
  void newGame();
  void tapCell(int cell);
  void giveHint();
  void save();
};
