#pragma once
// One of Vaachak's home categories (Library, Get books, Productivity, Tools,
// Games) as a themed list. Rows that only need the Activity stack open here;
// rows that need Home's state (continue reading, bookmarks, reading stats)
// are handed back to Home as a MenuResult carrying the VaachakAction.

#include <cstdint>

#include "activities/UiListActivity.h"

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
  UnitConverter,
  GitaQuote,
  Sudoku,
  Minesweeper,
  Memory,
};

const char* vaachakCategoryTitle(VaachakCategory category);

class VaachakCategoryActivity final : public UiListActivity {
 public:
  struct Flags {
    bool hasCurrentBook = false;
    bool hasSavedItems = false;
    bool hasReadingStats = false;
  };

  VaachakCategoryActivity(GfxRenderer& renderer, MappedInputManager& mappedInput, VaachakCategory category,
                          Flags flags);

 protected:
  int listCount() const override { return count; }
  void buildScreen(UiScreen& screen) override;
  void activateIndex(int index) override;

 private:
  struct Row {
    VaachakAction action;
    const char* label;
    const char* subtitle;
  };
  static constexpr int kMaxRows = 6;
  Row rows[kMaxRows] = {};
  int count = 0;
  VaachakCategory category;

  void add(VaachakAction action, const char* label, const char* subtitle = nullptr);
  void openChild(std::unique_ptr<Activity> child);
};
