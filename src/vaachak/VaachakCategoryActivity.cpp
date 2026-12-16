#include "VaachakCategoryActivity.h"

#include <I18n.h>
#include <Logging.h>
#include <Memory.h>

#include "activities/ActivityManager.h"
#include "activities/settings/OpdsServerListActivity.h"
#include "components/CatalogScreens.h"
#include "games/MemoryActivity.h"
#include "games/MinesweeperActivity.h"
#include "games/SudokuActivity.h"
#include "today/TodayActivity.h"
#include "tools/GitaActivity.h"
#include "tools/UnitsActivity.h"

namespace fui = freeink::ui;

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
    : UiListActivity("VaachakCategory", renderer, mappedInput), category(category) {
  switch (category) {
    case VaachakCategory::Library:
      if (flags.hasCurrentBook) add(VaachakAction::ContinueReading, tr(STR_CONTINUE_READING));
      add(VaachakAction::BooksAndFiles, tr(STR_VK_BOOKS_AND_FILES), tr(STR_BROWSE_FILES));
      add(VaachakAction::LibraryView, tr(STR_LIBRARY));
      if (flags.hasSavedItems) add(VaachakAction::SavedItems, tr(STR_BOOKMARKS));
      if (flags.hasReadingStats) add(VaachakAction::ReadingStats, tr(STR_READING_STATS));
      break;
    case VaachakCategory::GetBooks:
      add(VaachakAction::OnlineCatalogs, tr(STR_VK_ONLINE_CATALOGS), tr(STR_VK_ONLINE_CATALOGS_SUB));
      add(VaachakAction::FileTransfer, tr(STR_FILE_TRANSFER), tr(STR_VK_TRANSFER_SUB));
      add(VaachakAction::MyCatalogs, tr(STR_VK_MY_CATALOGS), tr(STR_VK_MY_CATALOGS_SUB));
      break;
    case VaachakCategory::Productivity:
      add(VaachakAction::Today, tr(STR_VK_TODAY), tr(STR_VK_TODAY_SUB));
      break;
    case VaachakCategory::Tools:
      add(VaachakAction::UnitConverter, tr(STR_VK_UNIT_CONVERTER), tr(STR_VK_UNIT_CONVERTER_SUB));
      add(VaachakAction::GitaQuote, tr(STR_VK_GITA_QUOTE), tr(STR_VK_GITA_QUOTE_SUB));
      break;
    case VaachakCategory::Games:
      add(VaachakAction::Sudoku, tr(STR_VK_SUDOKU));
      add(VaachakAction::Minesweeper, tr(STR_VK_MINESWEEPER));
      add(VaachakAction::Memory, tr(STR_VK_MEMORY));
      break;
  }
}

void VaachakCategoryActivity::add(const VaachakAction action, const char* label, const char* subtitle) {
  if (count >= kMaxRows) return;
  rows[count++] = Row{action, label, subtitle};
}

void VaachakCategoryActivity::buildScreen(UiScreen& screen) {
  catalogScreenHeader(screen, renderer, mappedInput, target, vaachakCategoryTitle(category));
  fui::ListItem items[kMaxRows];
  for (int i = 0; i < count; ++i) {
    items[i].label = rows[i].label;
    if (rows[i].subtitle) items[i].subtitle = rows[i].subtitle;
    items[i].actionValue = static_cast<int16_t>(i);
  }
  fui::ListProps props;
  props.items = items;
  props.count = static_cast<uint16_t>(count);
  props.action = ACTION_ROW;
  props.inputMask = fui::InputTouch;
  syncListViewport(screen, props);
  screen.list(props);
}

void VaachakCategoryActivity::openChild(std::unique_ptr<Activity> child) {
  if (!child) {
    LOG_ERR("VKCAT", "Cannot allocate app");
    requestUpdate();
    return;
  }
  app.clearTapFlash();
  startActivityForResult(std::move(child), [this](const ActivityResult&) { requestUpdate(); });
}

void VaachakCategoryActivity::activateIndex(const int index) {
  if (index < 0 || index >= count) return;
  const VaachakAction action = rows[index].action;
  switch (action) {
    case VaachakAction::BooksAndFiles:
      activityManager.goToFileBrowser();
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
    case VaachakAction::ContinueReading:
    case VaachakAction::SavedItems:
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
