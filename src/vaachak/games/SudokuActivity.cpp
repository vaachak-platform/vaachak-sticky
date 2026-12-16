#include "SudokuActivity.h"

#include <Arduino.h>
#include <Logging.h>

#include <cstdio>

#include "vaachak/common/SdText.h"

namespace {
constexpr char kSaveName[] = "sudoku.bin";
// Bump when sudoku::Game's layout changes so an old save is ignored.
constexpr uint32_t kSaveVersion = 1;
struct Save {
  uint32_t version;
  uint8_t level;
  sudoku::Game game;
};
}  // namespace

void SudokuActivity::onEnter() {
  Activity::onEnter();
  // Save is about 0.4 KB: a heap block keeps it off the loop task's stack.
  auto saved = std::unique_ptr<Save>(new (std::nothrow) Save());
  if (saved && vaachak::loadBlob(kSaveName, saved.get(), sizeof(Save)) && saved->version == kSaveVersion &&
      saved->game.solvedFlag == 0) {
    game = saved->game;
    level = static_cast<sudoku::Level>(saved->level % sudoku::kLevelCount);
  } else {
    newGame();
  }
  requestUpdate();
}

void SudokuActivity::onExit() {
  if (dirty) save();
  Activity::onExit();
}

void SudokuActivity::save() {
  auto blob = std::unique_ptr<Save>(new (std::nothrow) Save());
  if (!blob) {
    LOG_ERR("SUDOKU", "No memory to save");
    return;
  }
  blob->version = kSaveVersion;
  blob->level = static_cast<uint8_t>(level);
  blob->game = game;
  if (vaachak::saveBlob(kSaveName, blob.get(), sizeof(Save))) dirty = false;
}

void SudokuActivity::newGame() {
  uint32_t rng = static_cast<uint32_t>(micros()) ^ (static_cast<uint32_t>(millis()) * 2654435761u);
  sudoku::Puzzle puzzle;
  bool made = false;
  // Hard and Expert need tens of attempts at under a millisecond each.
  for (int round = 0; round < 40 && !made; ++round) made = sudoku::generate(puzzle, level, work, rng, 24);
  if (!made) {
    LOG_ERR("SUDOKU", "No puzzle at level %d; taking any level", static_cast<int>(level));
    while (!sudoku::fillComplete(puzzle.solution, work, rng) || !sudoku::carve(puzzle, puzzle.solution, work, rng)) {
    }
  }
  game = sudoku::Game{};
  sudoku::startGame(game, puzzle);
  cursor = 40;
  notesMode = false;
  dirty = true;
}

SudokuActivity::Layout SudokuActivity::layout() const {
  const auto b = vaachak::contentArea(renderer, mappedInput).body;
  Layout l;
  constexpr int gap = 6;
  const int padH = 52;
  const int toolH = 46;
  const int controls = padH + toolH + 3 * gap;
  int side = b.w;
  if (side > b.h - controls) side = b.h - controls;
  l.cell = side / sudoku::kSize;
  side = l.cell * sudoku::kSize;
  l.board = vaachak::Box{b.x + (b.w - side) / 2, b.y, side, side};

  const int padY = l.board.bottom() + gap * 2;
  const int padW = (b.w - 8 * 4) / sudoku::kSize;
  for (int d = 0; d < sudoku::kSize; ++d) l.pad[d] = vaachak::Box{b.x + d * (padW + 4), padY, padW, padH};

  const int toolY = padY + padH + gap;
  const int toolW = (b.w - 5 * gap) / 6;
  vaachak::Box* tools[] = {&l.notes, &l.erase, &l.undo, &l.hint, &l.level, &l.newGame};
  for (int i = 0; i < 6; ++i) *tools[i] = vaachak::Box{b.x + i * (toolW + gap), toolY, toolW, toolH};
  return l;
}

void SudokuActivity::tapCell(const int cell) {
  cursor = cell;
  if (game.solvedFlag) return;
  if (notesMode && !sudoku::isGiven(game, cell) && sudoku::valueAt(game, cell) == 0) {
    sudoku::holdCell(game, cell);
  } else {
    sudoku::tapCell(game, cell);
  }
  dirty = true;
  if (game.solvedFlag) save();
}

void SudokuActivity::giveHint() {
  if (game.solvedFlag) return;
  uint8_t known[sudoku::kCells];
  for (int c = 0; c < sudoku::kCells; ++c) {
    const uint8_t v = sudoku::valueAt(game, c);
    known[c] = (v != 0 && v == game.puzzle.solution[c]) ? v : 0;
  }
  // A wrong entry is the most useful hint there is: point at it first.
  int cell = sudoku::firstWrong(game);
  if (cell >= sudoku::kCells) {
    const sudoku::Hint hint = sudoku::nextHint(known, sudoku::Technique::Swordfish);
    if (!hint.found) return;
    cell = hint.cell;
  }
  game.hintCell = static_cast<uint8_t>(cell);
  game.hintDigit = game.puzzle.solution[cell];
  game.armed = game.hintDigit;
  if (game.hintsUsed < 255) ++game.hintsUsed;
  cursor = cell;
  dirty = true;
}

void SudokuActivity::loop() {
  if (vaachak::backRequested(mappedInput, renderer)) {
    finish();
    return;
  }
  using B = MappedInputManager::Button;
  const int row = sudoku::rowOf(cursor), col = sudoku::columnOf(cursor);
  auto moveTo = [this](const int r, const int c) {
    cursor = sudoku::cellAt((r + sudoku::kSize) % sudoku::kSize, (c + sudoku::kSize) % sudoku::kSize);
    requestUpdate();
  };
  if (mappedInput.wasReleased(B::Up)) return moveTo(row - 1, col);
  if (mappedInput.wasReleased(B::Down)) return moveTo(row + 1, col);
  if (mappedInput.wasReleased(B::Left)) return moveTo(row, col - 1);
  if (mappedInput.wasReleased(B::Right)) return moveTo(row, col + 1);
  if (mappedInput.wasReleased(B::Confirm)) {
    tapCell(cursor);
    requestUpdate();
    return;
  }
  if (mappedInput.wasReleased(B::PageForward) || mappedInput.wasReleased(B::PageBack)) {
    const int step = mappedInput.wasReleased(B::PageForward) ? 1 : sudoku::kSize - 1;
    game.armed = static_cast<uint8_t>((game.armed - 1 + step) % sudoku::kSize + 1);
    requestUpdate();
    return;
  }

  int x = 0, y = 0;
  if (!mappedInput.wasScreenTapped(x, y)) return;
  const Layout l = layout();
  if (l.board.contains(x, y)) {
    const int c = (x - l.board.x) / l.cell, r = (y - l.board.y) / l.cell;
    if (c < sudoku::kSize && r < sudoku::kSize) tapCell(sudoku::cellAt(r, c));
  } else if (l.notes.contains(x, y)) {
    notesMode = !notesMode;
  } else if (l.erase.contains(x, y)) {
    if (sudoku::eraseCell(game, cursor)) dirty = true;
  } else if (l.undo.contains(x, y)) {
    if (sudoku::undoOnce(game)) dirty = true;
  } else if (l.hint.contains(x, y)) {
    giveHint();
  } else if (l.level.contains(x, y)) {
    level = static_cast<sudoku::Level>((static_cast<int>(level) + 1) % sudoku::kLevelCount);
  } else if (l.newGame.contains(x, y)) {
    newGame();
  } else {
    bool hit = false;
    for (int d = 0; d < sudoku::kSize && !hit; ++d) {
      if (l.pad[d].contains(x, y)) {
        game.armed = static_cast<uint8_t>(d + 1);
        hit = true;
      }
    }
    if (!hit) return;
  }
  requestUpdate();
}

void SudokuActivity::render(RenderLock&&) {
  renderer.clearScreen();
  vaachak::drawChrome(renderer, mappedInput, tr(STR_VK_SUDOKU));
  const Layout l = layout();
  const int cs = l.cell;
  const int bigFont = cs >= 44 ? UI_12_FONT_ID : UI_10_FONT_ID;

  for (int cell = 0; cell < sudoku::kCells; ++cell) {
    const vaachak::Box box{l.board.x + sudoku::columnOf(cell) * cs, l.board.y + sudoku::rowOf(cell) * cs, cs, cs};
    const uint8_t v = sudoku::valueAt(game, cell);
    const bool lit = v != 0 && v == game.armed;
    if (lit) renderer.fillRect(box.x + 1, box.y + 1, box.w - 1, box.h - 1, true);
    if (v != 0) {
      const char text[2] = {static_cast<char>('0' + v), 0};
      vaachak::centeredIn(renderer, bigFont, box, text, !lit,
                          sudoku::isGiven(game, cell) ? EpdFontFamily::BOLD : EpdFontFamily::REGULAR);
      if (sudoku::isClashing(game, cell)) {
        renderer.fillRect(box.x + 6, box.bottom() - 6, box.w - 12, 3, !lit);
      }
    } else {
      const sudoku::Mask notes = sudoku::visibleNotes(game, cell);
      for (int d = 1; d <= sudoku::kSize && notes; ++d) {
        if (!(notes & sudoku::bitFor(d))) continue;
        const char text[2] = {static_cast<char>('0' + d), 0};
        const vaachak::Box sub{box.x + ((d - 1) % 3) * cs / 3, box.y + ((d - 1) / 3) * cs / 3, cs / 3, cs / 3};
        vaachak::centeredIn(renderer, SMALL_FONT_ID, sub, text);
      }
    }
    if (cell == cursor) renderer.drawRect(box.x + 3, box.y + 3, box.w - 5, box.h - 5, 3, !lit);
    if (cell == game.hintCell && v == 0)
      renderer.drawRoundedRect(box.x + 6, box.y + 6, box.w - 11, box.h - 11, 2, 6, true);
  }
  for (int i = 0; i <= sudoku::kSize; ++i) {
    const int w = (i % 3 == 0) ? 3 : 1;
    renderer.fillRect(l.board.x + i * cs - (w > 1 ? 1 : 0), l.board.y, w, l.board.h + 1, true);
    renderer.fillRect(l.board.x, l.board.y + i * cs - (w > 1 ? 1 : 0), l.board.w + 1, w, true);
  }

  for (int d = 0; d < sudoku::kSize; ++d) {
    const char text[2] = {static_cast<char>('1' + d), 0};
    vaachak::button(renderer, l.pad[d], text, game.armed == d + 1);
    if (sudoku::placedCount(game, d + 1) >= sudoku::kSize) {
      renderer.drawLine(l.pad[d].x + 6, l.pad[d].bottom() - 8, l.pad[d].x + l.pad[d].w - 6, l.pad[d].bottom() - 8,
                        game.armed != d + 1);
    }
  }
  vaachak::button(renderer, l.notes, tr(STR_VK_NOTES), notesMode, SMALL_FONT_ID);
  vaachak::button(renderer, l.erase, tr(STR_VK_ERASE), false, SMALL_FONT_ID);
  vaachak::button(renderer, l.undo, tr(STR_VK_UNDO), false, SMALL_FONT_ID);
  vaachak::button(renderer, l.hint, tr(STR_VK_HINT), false, SMALL_FONT_ID);
  vaachak::button(renderer, l.level, sudoku::levelName(level), false, SMALL_FONT_ID);
  vaachak::button(renderer, l.newGame, tr(STR_VK_NEW), false, SMALL_FONT_ID);

  if (game.solvedFlag) GUI.drawPopup(renderer, tr(STR_VK_SOLVED));
  vaachak::drawHints(renderer, mappedInput, tr(STR_SELECT));
  renderer.displayBuffer();
}
