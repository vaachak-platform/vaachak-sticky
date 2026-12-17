#pragma once
// Vaachak Library, as on the X4: one screen with Recent, Books, Files and
// Saved tabs. Recent lists the books opened lately with their progress,
// Books lists every book on the SD card, Files walks folders, and Saved lists
// the books that have bookmarks.

#include <cstdint>
#include <string>
#include <vector>

#include "activities/Activity.h"
#include "vaachak/VaachakScreen.h"

namespace vaachak {

class LibraryActivity final : public Activity {
 public:
  enum class Tab : uint8_t { Recent, Books, Files, Saved };

  // highlightPath, when listed, starts selected and scrolled into view: Get
  // Books uses it to point at the book it just downloaded.
  LibraryActivity(GfxRenderer& renderer, MappedInputManager& mappedInput, Tab first = Tab::Recent,
                  std::string highlightPath = {})
      : Activity("VaachakLibrary", renderer, mappedInput), tab(first), highlight(std::move(highlightPath)) {}
  void onEnter() override;
  void loop() override;
  void render(RenderLock&&) override;

 private:
  struct Entry {
    std::string title, detail, value, path, type;
    uint32_t added = 0;  // FAT date<<16|time, newest of created and modified
    bool dir = false;
  };
  struct Layout {
    Box tabs;
    int listTop = 0, rowH = 0, rows = 0;
  };

  static constexpr int kTabCount = 4;
  // Caps the Books scan: titles only, about 100 bytes a row.
  static constexpr size_t kMaxBooks = 300;
  static constexpr int kMaxDepth = 4;

  Tab tab;
  std::string highlight;
  std::vector<Entry> entries;
  std::string cwd = "/";
  int selected = -1;  // -1 until a button is used on touch boards
  int top = 0;
  bool truncated = false;
  char nameBuf[256] = {};

  Layout layout() const;
  void load();
  void selectHighlight();
  void loadRecent();
  void loadBooks();
  void scanDir(const std::string& dir, int depth);
  void loadFiles();
  void loadSaved();
  void switchTab(int next);
  void activate(int index);
  void openBookmarks(const Entry& entry);
  void page(int dir);
};

}  // namespace vaachak
