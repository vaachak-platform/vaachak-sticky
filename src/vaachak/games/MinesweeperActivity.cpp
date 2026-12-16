#include "MinesweeperActivity.h"

#include <Arduino.h>

#include <cstdio>

void MinesweeperActivity::onEnter() {
  Activity::onEnter();
  newGame();
  requestUpdate();
}

void MinesweeperActivity::newGame() {
  game = minesweeper::Game{};
  minesweeper::start(game, static_cast<uint32_t>(micros()) ^ (static_cast<uint32_t>(millis()) * 2654435761u));
  cursorC = game.columns / 2;
  cursorR = game.rows / 2;
  flagMode = false;
}

MinesweeperActivity::Layout MinesweeperActivity::layout() const {
  const auto b = vaachak::contentArea(renderer, mappedInput).body;
  Layout l;
  constexpr int gap = 8;
  const int barH = 50;
  const int statusH = renderer.getLineHeight(UI_12_FONT_ID) + 8;
  const int availH = b.h - statusH - barH - 2 * gap;
  int cell = b.w / game.columns;
  if (cell * game.rows > availH) cell = availH / game.rows;
  l.cell = cell;
  l.status = vaachak::Box{b.x, b.y, b.w, statusH};
  l.board = vaachak::Box{b.x + (b.w - cell * game.columns) / 2, b.y + statusH, cell * game.columns, cell * game.rows};
  const int barY = l.board.bottom() + gap;
  const int w = (b.w - 2 * gap) / 3;
  l.dig = vaachak::Box{b.x, barY, w, barH};
  l.flag = vaachak::Box{b.x + w + gap, barY, w, barH};
  l.newGame = vaachak::Box{b.x + 2 * (w + gap), barY, w, barH};
  return l;
}

void MinesweeperActivity::act(const int column, const int row, const bool flag) {
  cursorC = column;
  cursorR = row;
  if (flag) {
    minesweeper::toggleFlag(game, column, row);
  } else {
    minesweeper::dig(game, column, row);
  }
}

void MinesweeperActivity::loop() {
  if (vaachak::backRequested(mappedInput, renderer)) {
    finish();
    return;
  }
  using B = MappedInputManager::Button;
  auto moveBy = [this](const int dc, const int dr) {
    cursorC = (cursorC + dc + game.columns) % game.columns;
    cursorR = (cursorR + dr + game.rows) % game.rows;
    requestUpdate();
  };
  if (mappedInput.wasReleased(B::Up)) return moveBy(0, -1);
  if (mappedInput.wasReleased(B::Down)) return moveBy(0, 1);
  if (mappedInput.wasReleased(B::Left)) return moveBy(-1, 0);
  if (mappedInput.wasReleased(B::Right)) return moveBy(1, 0);
  if (mappedInput.wasReleased(B::Confirm)) {
    if (minesweeper::over(game)) {
      newGame();
    } else {
      act(cursorC, cursorR, false);
    }
    requestUpdate();
    return;
  }
  if (mappedInput.wasReleased(B::PageForward) || mappedInput.wasReleased(B::PageBack)) {
    act(cursorC, cursorR, true);
    requestUpdate();
    return;
  }

  int x = 0, y = 0;
  if (mappedInput.wasScreenLongPress(x, y)) {
    const Layout l = layout();
    if (l.board.contains(x, y)) {
      act((x - l.board.x) / l.cell, (y - l.board.y) / l.cell, true);
      requestUpdate();
    }
    return;
  }
  if (!mappedInput.wasScreenTapped(x, y)) return;
  const Layout l = layout();
  if (l.board.contains(x, y)) {
    act((x - l.board.x) / l.cell, (y - l.board.y) / l.cell, flagMode);
  } else if (l.dig.contains(x, y)) {
    flagMode = false;
  } else if (l.flag.contains(x, y)) {
    flagMode = true;
  } else if (l.newGame.contains(x, y)) {
    newGame();
  } else {
    return;
  }
  requestUpdate();
}

void MinesweeperActivity::render(RenderLock&&) {
  renderer.clearScreen();
  vaachak::drawChrome(renderer, mappedInput, tr(STR_VK_MINESWEEPER));
  const Layout l = layout();
  const int cs = l.cell;
  const bool lost = game.status == minesweeper::Status::Lost;

  char line[64];
  if (game.status == minesweeper::Status::Won) {
    std::snprintf(line, sizeof(line), "%s", tr(STR_VK_YOU_WON));
  } else if (lost) {
    std::snprintf(line, sizeof(line), "%s", tr(STR_VK_BOOM));
  } else {
    std::snprintf(line, sizeof(line), tr(STR_VK_MINES_LEFT_FORMAT), minesweeper::minesRemaining(game));
  }
  vaachak::centeredIn(renderer, UI_12_FONT_ID, l.status, line, true, EpdFontFamily::BOLD);

  for (int c = 0; c < game.columns; ++c) {
    for (int r = 0; r < game.rows; ++r) {
      const vaachak::Box box{l.board.x + c * cs, l.board.y + r * cs, cs, cs};
      const uint8_t v = game.cell[c][r];
      const bool open = v & minesweeper::kRevealed;
      const bool mine = v & minesweeper::kMine;
      if (!open) {
        // Covered: a raised grey tile.
        renderer.fillRectDither(box.x + 2, box.y + 2, box.w - 4, box.h - 4, Color::LightGray);
      }
      renderer.drawRect(box.x, box.y, box.w + 1, box.h + 1, true);
      if (v & minesweeper::kFlagged) {
        const bool wrongFlag = lost && !mine;
        vaachak::centeredIn(renderer, UI_12_FONT_ID, box, wrongFlag ? "X" : "F", true, EpdFontFamily::BOLD);
      } else if (mine && (open || lost)) {
        if (open) renderer.fillRect(box.x + 1, box.y + 1, box.w - 1, box.h - 1, true);
        vaachak::centeredIn(renderer, UI_12_FONT_ID, box, "*", !open, EpdFontFamily::BOLD);
      } else if (open) {
        const int n = minesweeper::neighbouringMines(game, c, r);
        if (n > 0) {
          const char text[2] = {static_cast<char>('0' + n), 0};
          vaachak::centeredIn(renderer, UI_12_FONT_ID, box, text, true, EpdFontFamily::BOLD);
        }
      }
      if (c == cursorC && r == cursorR && !mappedInput.hasTouch()) {
        renderer.drawRect(box.x + 3, box.y + 3, box.w - 5, box.h - 5, 3, true);
      }
    }
  }

  vaachak::button(renderer, l.dig, tr(STR_VK_DIG), !flagMode);
  vaachak::button(renderer, l.flag, tr(STR_VK_FLAG), flagMode);
  vaachak::button(renderer, l.newGame, tr(STR_VK_NEW_GAME), false, UI_10_FONT_ID);
  vaachak::drawHints(renderer, mappedInput, tr(STR_VK_DIG));
  renderer.displayBuffer();
}
