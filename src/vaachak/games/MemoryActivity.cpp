#include "MemoryActivity.h"

#include <Arduino.h>

#include <cstdio>

namespace {
// Twelve faces, short enough for a card on the 5x5 grid.
constexpr const char* kFaces[12] = {"Om",    "Lotus", "Diya", "Moon",  "Sun",  "Star",
                                    "Mango", "Veena", "Kite", "Conch", "Bell", "Leaf"};
}  // namespace

void MemoryActivity::onEnter() {
  Activity::onEnter();
  rng = static_cast<uint32_t>(micros()) ^ (static_cast<uint32_t>(millis()) * 2654435761u);
  newGame();
  requestUpdate();
}

void MemoryActivity::newGame() {
  mp::reset(game, size, [this]() {
    rng ^= rng << 13;
    rng ^= rng >> 17;
    rng ^= rng << 5;
    return rng;
  });
  cursor = 0;
}

MemoryActivity::Layout MemoryActivity::layout() const {
  const auto b = vaachak::contentArea(renderer, mappedInput).body;
  Layout l;
  constexpr int gap = 8;
  const int barH = 50;
  const int statusH = renderer.getLineHeight(UI_12_FONT_ID) + 8;
  l.status = vaachak::Box{b.x, b.y, b.w, statusH};
  const int cols = mp::COLS[game.size], rows = mp::ROWS[game.size];
  const int gridTop = b.y + statusH + gap;
  const int gridH = b.bottom() - barH - gap - gridTop;
  const int cw = (b.w - (cols - 1) * gap) / cols;
  const int ch = (gridH - (rows - 1) * gap) / rows;
  for (int k = 0; k < cols * rows; ++k) {
    l.cards[k] = vaachak::Box{b.x + (k % cols) * (cw + gap), gridTop + (k / cols) * (ch + gap), cw, ch};
  }
  const int w = (b.w - gap) / 2;
  l.size = vaachak::Box{b.x, b.bottom() - barH, w, barH};
  l.newGame = vaachak::Box{b.x + w + gap, b.bottom() - barH, w, barH};
  return l;
}

void MemoryActivity::tapCard(const int k) {
  cursor = k;
  mp::tap(game, k);
}

void MemoryActivity::loop() {
  if (vaachak::backRequested(mappedInput, renderer)) {
    finish();
    return;
  }
  using B = MappedInputManager::Button;
  const int cols = mp::COLS[game.size], n = mp::cellsFor(game.size);
  auto moveBy = [this, n](const int d) {
    cursor = (cursor + d + n) % n;
    requestUpdate();
  };
  if (mappedInput.wasReleased(B::Left)) return moveBy(-1);
  if (mappedInput.wasReleased(B::Right)) return moveBy(1);
  if (mappedInput.wasReleased(B::Up)) return moveBy(-cols);
  if (mappedInput.wasReleased(B::Down)) return moveBy(cols);
  if (mappedInput.wasReleased(B::Confirm)) {
    if (mp::won(game)) {
      newGame();
    } else {
      tapCard(cursor);
    }
    requestUpdate();
    return;
  }

  int x = 0, y = 0;
  if (!mappedInput.wasScreenTapped(x, y)) return;
  const Layout l = layout();
  for (int k = 0; k < n; ++k) {
    if (l.cards[k].contains(x, y)) {
      tapCard(k);
      requestUpdate();
      return;
    }
  }
  if (l.size.contains(x, y)) {
    size = (size + 1) % mp::SIZES;
    newGame();
    requestUpdate();
  } else if (l.newGame.contains(x, y)) {
    newGame();
    requestUpdate();
  }
}

void MemoryActivity::render(RenderLock&&) {
  renderer.clearScreen();
  vaachak::drawChrome(renderer, mappedInput, tr(STR_VK_MEMORY));
  const Layout l = layout();
  char line[64];
  if (mp::won(game)) {
    std::snprintf(line, sizeof(line), "%s", tr(STR_VK_YOU_WON));
  } else {
    std::snprintf(line, sizeof(line), tr(STR_VK_PAIRS_FORMAT), game.found, mp::pairsFor(game.size), game.flips);
  }
  vaachak::centeredIn(renderer, UI_12_FONT_ID, l.status, line, true, EpdFontFamily::BOLD);

  const int n = mp::cellsFor(game.size);
  for (int k = 0; k < n; ++k) {
    if (mp::isBlank(game, k)) continue;
    const auto& box = l.cards[k];
    switch (game.st[k]) {
      case mp::DOWN:
        renderer.fillRectDither(box.x, box.y, box.w, box.h, Color::DarkGray);
        renderer.drawRoundedRect(box.x, box.y, box.w, box.h, 2, 8, true);
        break;
      case mp::UP:
        renderer.fillRect(box.x, box.y, box.w, box.h, true);
        vaachak::centeredIn(renderer, UI_12_FONT_ID, box, kFaces[game.sym[k] % 12], false, EpdFontFamily::BOLD);
        break;
      default:  // kept
        renderer.drawRoundedRect(box.x, box.y, box.w, box.h, 2, 8, true);
        vaachak::centeredIn(renderer, UI_10_FONT_ID, box, kFaces[game.sym[k] % 12]);
        break;
    }
    if (k == cursor && !mappedInput.hasTouch()) {
      renderer.drawRect(box.x - 4, box.y - 4, box.w + 8, box.h + 8, 2, true);
    }
  }

  std::snprintf(line, sizeof(line), tr(STR_VK_SIZE_FORMAT), mp::sizeName(game.size));
  vaachak::button(renderer, l.size, line, false, UI_10_FONT_ID);
  vaachak::button(renderer, l.newGame, tr(STR_VK_NEW_GAME), false, UI_10_FONT_ID);
  vaachak::drawHints(renderer, mappedInput, tr(STR_SELECT));
  renderer.displayBuffer();
}
