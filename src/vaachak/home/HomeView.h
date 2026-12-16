#pragma once
// Vaachak Home, laid out as on the X4: a header with the date and battery, a
// "today" line with the Panchang tithi, a dark continue-reading card, an
// "Also reading" strip and a 2x3 grid of category tiles.
//
// Layout is pure geometry so HomeActivity::loop() hit-tests the same boxes
// render() draws.

#include <GfxRenderer.h>

#include <string>

#include "MappedInputManager.h"
#include "vaachak/VaachakScreen.h"

namespace vaachak::home {

constexpr int kTileCount = 6;
// Selection index: 0 = continue card, 1..6 = tiles in reading order.
constexpr int kSelectableCount = 1 + kTileCount;

enum class Tile : uint8_t { Library, GetBooks, Productivity, Tools, Games, Settings };

struct Layout {
  int left = 0, width = 0;
  int headerY = 0, ruleY = 0, todayY = 0;
  Box card;
  Box also;
  Box tiles[kTileCount];
};

struct Data {
  std::string todayLine;  // "Wed, 16 Dec 2026 · Shukla Saptami", or a hint
  int battery = -1;       // 0..100, or -1 when unknown
  bool hasBook = false;
  std::string title, author, meta;
  int progress = -1;  // 0..100, or -1 when unknown
  bool hasAlso = false;
  std::string alsoTitle, alsoKind;
};

Layout layout(const GfxRenderer& renderer);
void draw(const GfxRenderer& renderer, const Layout& l, const Data& d, int selected);

// "EPUB", "XTC", "TXT" or "File", the same label on every screen.
const char* bookKind(const std::string& path);

// Selection after a directional button: Up/Down move between the card and
// the tile rows, Left/Right step through every target in order.
int moveSelection(int selected, MappedInputManager::Button button);

}  // namespace vaachak::home
