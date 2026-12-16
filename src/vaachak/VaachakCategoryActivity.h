#pragma once
// One of Vaachak's home categories (Library, Get books, Productivity, Tools,
// Games) as a themed list. Rows that only need the Activity stack open here;
// rows that need Home's state (continue reading, bookmarks, reading stats)
// are handed back to Home as a MenuResult carrying the VaachakAction.

#include <cstdint>

#include <memory>

#include "activities/Activity.h"

enum class VaachakCategory : uint8_t { Library, GetBooks, Productivity, Tools, Games };

enum class VaachakAction : int {
  ContinueReading,
  BooksAndFiles,
  LibraryView,
  SavedItems,
  ReadingStats,
  OnlineCatalogs,
  FileTransfer,
  MyCatalogs,
  Today,
  Calendar,
  Panchang,
  Mantra,
  UnitConverter,
  GitaQuote,
  Sudoku,
  Minesweeper,
  Memory,
};

const char* vaachakCategoryTitle(VaachakCategory category);

class VaachakCategoryActivity final : public Activity {
 public:
  struct Flags {
    bool hasCurrentBook = false;
    bool hasSavedItems = false;
    bool hasReadingStats = false;
  };

  VaachakCategoryActivity(GfxRenderer& renderer, MappedInputManager& mappedInput, VaachakCategory category,
                          Flags flags);

  void onEnter() override;
  void loop() override;
  void render(RenderLock&&) override;

 private:
  struct Row {
    VaachakAction action;
    const char* label;
    const char* subtitle;
  };
  static constexpr int kMaxRows = 6;
  int selected = -1;  // -1 until a button is used on touch boards
  Row rows[kMaxRows] = {};
  int count = 0;
  VaachakCategory category;

  void add(VaachakAction action, const char* label, const char* subtitle = nullptr);
  void openChild(std::unique_ptr<Activity> child);
  void activateIndex(int index);
  int rowTop() const;
};
