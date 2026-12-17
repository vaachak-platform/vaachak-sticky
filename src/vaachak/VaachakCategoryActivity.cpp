#include "VaachakCategoryActivity.h"

#include <I18n.h>
#include <Logging.h>
#include <Memory.h>

#include "VaachakScreen.h"
#include "activities/ActivityManager.h"
#include "activities/settings/OpdsServerListActivity.h"
#include "games/MemoryActivity.h"
#include "games/MinesweeperActivity.h"
#include "games/SudokuActivity.h"
#include "library/LibraryActivity.h"
#include "today/CalendarActivity.h"
#include "today/TodayActivity.h"
#include "tools/GitaActivity.h"
#include "tools/UnitsActivity.h"

const char* vaachakCategoryTitle(const VaachakCategory category) {
  switch (category) {
    case VaachakCategory::Library:
      return tr(STR_LIBRARY);
    case VaachakCategory::GetBooks:
      return tr(STR_VK_GET_BOOKS);
    case VaachakCategory::Productivity:
      return tr(STR_VK_PRODUCTIVITY);
    case VaachakCategory::Tools:
      return tr(STR_VK_TOOLS);
    case VaachakCategory::Games:
      return tr(STR_VK_GAMES);
  }
  return "";
}

VaachakCategoryActivity::VaachakCategoryActivity(GfxRenderer& renderer, MappedInputManager& mappedInput,
                                                 const VaachakCategory category, const Flags flags)
    : Activity("VaachakCategory", renderer, mappedInput), category(category) {
  switch (category) {
    case VaachakCategory::Library:
      if (flags.hasCurrentBook)
        add(VaachakAction::ContinueReading, tr(STR_VK_CONTINUE_READING), tr(STR_VK_CONTINUE_SUB));
      add(VaachakAction::BooksAndFiles, tr(STR_VK_BOOKS_AND_FILES), tr(STR_VK_BOOKS_AND_FILES_SUB));
      add(VaachakAction::SavedItems, tr(STR_BOOKMARKS), tr(STR_VK_BOOKMARKS_SUB));
      add(VaachakAction::LibraryView, tr(STR_VK_BOOKSHELF), tr(STR_VK_BOOKSHELF_SUB));
      if (flags.hasReadingStats)
        add(VaachakAction::ReadingStats, tr(STR_VK_READING_STATS), tr(STR_VK_READING_STATS_SUB));
      break;
    case VaachakCategory::GetBooks:
      add(VaachakAction::OnlineCatalogs, tr(STR_VK_ONLINE_CATALOGS), tr(STR_VK_ONLINE_CATALOGS_SUB));
      add(VaachakAction::FileTransfer, tr(STR_VK_WIFI_TRANSFER), tr(STR_VK_TRANSFER_SUB));
      add(VaachakAction::MyCatalogs, tr(STR_VK_MY_CATALOGS), tr(STR_VK_MY_CATALOGS_SUB));
      break;
    case VaachakCategory::Productivity:
      add(VaachakAction::Calendar, tr(STR_VK_CALENDAR), tr(STR_VK_CALENDAR_SUB));
      add(VaachakAction::Panchang, tr(STR_VK_PANCHANG), tr(STR_VK_PANCHANG_SUB));
      add(VaachakAction::Mantra, tr(STR_VK_DAILY_MANTRA_TITLE), tr(STR_VK_MANTRA_SUB));
      add(VaachakAction::Today, tr(STR_VK_TODAY), tr(STR_VK_TODAY_SUB));
      break;
    case VaachakCategory::Tools:
      add(VaachakAction::UnitConverter, tr(STR_VK_UNIT_CONVERTER), tr(STR_VK_UNIT_CONVERTER_SUB));
      add(VaachakAction::GitaQuote, tr(STR_VK_GITA_QUOTE), tr(STR_VK_GITA_QUOTE_SUB));
      break;
    case VaachakCategory::Games:
      add(VaachakAction::Sudoku, tr(STR_VK_SUDOKU), tr(STR_VK_SUDOKU_SUB));
      add(VaachakAction::Minesweeper, tr(STR_VK_MINESWEEPER), tr(STR_VK_MINESWEEPER_SUB));
      add(VaachakAction::Memory, tr(STR_VK_MEMORY), tr(STR_VK_MEMORY_SUB));
      break;
  }
}

void VaachakCategoryActivity::add(const VaachakAction action, const char* label, const char* subtitle) {
  if (count >= kMaxRows) return;
  rows[count++] = Row{action, label, subtitle};
}

void VaachakCategoryActivity::onEnter() {
  Activity::onEnter();
  selected = mappedInput.hasTouchHardware() ? -1 : 0;
  requestUpdate();
}

int VaachakCategoryActivity::rowTop() const { return vaachak::chrome(renderer).bodyTop; }

void VaachakCategoryActivity::loop() {
  using B = MappedInputManager::Button;
  if (vaachak::backRequested(mappedInput, renderer)) {
    finish();
    return;
  }
  int x = 0, y = 0;
  if (mappedInput.wasScreenTapped(x, y)) {
    const int rowH = vaachak::rowHeight(renderer, true);
    if (y >= rowTop()) activateIndex((y - rowTop()) / rowH);
    return;
  }
  if (mappedInput.wasReleased(B::Confirm)) {
    activateIndex(selected < 0 ? 0 : selected);
    return;
  }
  for (const B b : {B::Up, B::Left, B::Down, B::Right}) {
    if (!mappedInput.wasPressed(b) || count == 0) continue;
    const int dir = b == B::Up || b == B::Left ? -1 : 1;
    selected = selected < 0 ? 0 : (selected + dir + count) % count;
    requestUpdate();
    return;
  }
}

void VaachakCategoryActivity::render(RenderLock&&) {
  renderer.clearScreen();
  vaachak::drawHeader(renderer, mappedInput, vaachakCategoryTitle(category));
  const vaachak::Chrome c = vaachak::chrome(renderer);
  const int rowH = vaachak::rowHeight(renderer, true);
  for (int i = 0; i < count; ++i) {
    const vaachak::Box row{c.left, rowTop() + i * rowH, c.width, rowH};
    vaachak::drawRow(renderer, row, rows[i].label, rows[i].subtitle, nullptr, i == selected);
  }
  const auto labels = mappedInput.mapLabels(tr(STR_BACK), tr(STR_SELECT), tr(STR_DIR_LEFT), tr(STR_DIR_RIGHT));
  GUI.drawButtonHints(renderer, labels.btn1, labels.btn2, labels.btn3, labels.btn4);
  renderer.displayBuffer();
}

void VaachakCategoryActivity::openChild(std::unique_ptr<Activity> child) {
  if (!child) {
    LOG_ERR("VKCAT", "Cannot allocate app");
    requestUpdate();
    return;
  }
  startActivityForResult(std::move(child), [this](const ActivityResult&) { requestUpdate(); });
}

void VaachakCategoryActivity::activateIndex(const int index) {
  if (index < 0 || index >= count) return;
  const VaachakAction action = rows[index].action;
  switch (action) {
    case VaachakAction::BooksAndFiles:
      openChild(makeUniqueNoThrow<vaachak::LibraryActivity>(renderer, mappedInput));
      return;
    case VaachakAction::LibraryView:
      activityManager.goToLibrary();
      return;
    case VaachakAction::OnlineCatalogs:
      activityManager.goToBrowser();
      return;
    case VaachakAction::FileTransfer:
      activityManager.goToFileTransfer();
      return;
    case VaachakAction::MyCatalogs:
      openChild(makeUniqueNoThrow<OpdsServerListActivity>(renderer, mappedInput));
      return;
    case VaachakAction::Calendar:
      openChild(makeUniqueNoThrow<vaachak::CalendarActivity>(renderer, mappedInput));
      return;
    case VaachakAction::Panchang:
      openChild(makeUniqueNoThrow<vaachak::PanchangActivity>(renderer, mappedInput));
      return;
    case VaachakAction::Mantra:
      openChild(makeUniqueNoThrow<vaachak::MantraActivity>(renderer, mappedInput));
      return;
    case VaachakAction::Today:
      openChild(makeUniqueNoThrow<TodayActivity>(renderer, mappedInput));
      return;
    case VaachakAction::UnitConverter:
      openChild(makeUniqueNoThrow<UnitsActivity>(renderer, mappedInput));
      return;
    case VaachakAction::GitaQuote:
      openChild(makeUniqueNoThrow<GitaActivity>(renderer, mappedInput));
      return;
    case VaachakAction::Sudoku:
      openChild(makeUniqueNoThrow<SudokuActivity>(renderer, mappedInput));
      return;
    case VaachakAction::Minesweeper:
      openChild(makeUniqueNoThrow<MinesweeperActivity>(renderer, mappedInput));
      return;
    case VaachakAction::Memory:
      openChild(makeUniqueNoThrow<MemoryActivity>(renderer, mappedInput));
      return;
    case VaachakAction::SavedItems:
      openChild(
          makeUniqueNoThrow<vaachak::LibraryActivity>(renderer, mappedInput, vaachak::LibraryActivity::Tab::Saved));
      return;
    case VaachakAction::ContinueReading:
    case VaachakAction::ReadingStats: {
      // Home owns these flows; hand the choice back.
      MenuResult result;
      result.action = static_cast<int>(action);
      setResult(ActivityResult{std::move(result)});
      finish();
      return;
    }
  }
}
