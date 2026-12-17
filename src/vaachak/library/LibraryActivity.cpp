#include "LibraryActivity.h"

#include <FsHelpers.h>
#include <HalStorage.h>
#include <I18n.h>
#include <Logging.h>
#include <Memory.h>
#include <strings.h>

#include <algorithm>
#include <cstdio>

#include "BookmarkStore.h"
#include "CrossPointState.h"
#include "RecentBooksStore.h"
#include "activities/ActivityManager.h"
#include "activities/home/RecentBookProgress.h"
#include "activities/reader/EpubReaderBookmarkListActivity.h"
#include "vaachak/home/HomeView.h"

namespace vaachak {

namespace {
bool isBook(const std::string& name) {
  return FsHelpers::hasEpubExtension(name) || FsHelpers::hasXtcExtension(name) || FsHelpers::hasTxtExtension(name) ||
         FsHelpers::hasMarkdownExtension(name);
}

std::string stem(const std::string& name) {
  const size_t slash = name.find_last_of('/');
  std::string base = slash == std::string::npos ? name : name.substr(slash + 1);
  const size_t dot = base.find_last_of('.');
  if (dot != std::string::npos && dot > 0) base.resize(dot);
  return base;
}

std::string join(const std::string& dir, const char* name) {
  return dir == "/" ? std::string("/") + name : dir + "/" + name;
}

// Folders the reader keeps for itself and Vaachak's app data.
bool hiddenDir(const char* name) { return name[0] == '.' || strcasecmp(name, "VAACHAK") == 0; }

StrId tabName(const int i) {
  static constexpr StrId kTabs[] = {StrId::STR_VK_TAB_RECENT, StrId::STR_VK_TAB_BOOKS, StrId::STR_VK_TAB_FILES,
                                    StrId::STR_VK_TAB_SAVED};
  return kTabs[i];
}
}  // namespace

void LibraryActivity::onEnter() {
  Activity::onEnter();
  selected = mappedInput.hasTouchHardware() ? -1 : 0;
  load();
  selectHighlight();
  requestUpdate();
}

void LibraryActivity::selectHighlight() {
  if (highlight.empty()) return;
  const auto it = std::find_if(entries.begin(), entries.end(), [this](const Entry& e) { return e.path == highlight; });
  highlight.clear();
  if (it == entries.end()) return;
  selected = static_cast<int>(it - entries.begin());
  const int rows = layout().rows;
  top = std::max(0, std::min(selected - rows / 2, static_cast<int>(entries.size()) - rows));
}

LibraryActivity::Layout LibraryActivity::layout() const {
  const Chrome c = chrome(renderer);
  Layout l;
  l.tabs = Box{c.left, c.bodyTop - 4, c.width, renderer.getLineHeight(UI_10_FONT_ID) + 16};
  l.listTop = l.tabs.bottom() + 10;
  l.rowH = rowHeight(renderer, true);
  l.rows = std::max(1, (c.bodyBottom - l.listTop) / l.rowH);
  return l;
}

void LibraryActivity::load() {
  entries.clear();
  truncated = false;
  top = 0;
  if (selected >= 0) selected = 0;
  switch (tab) {
    case Tab::Recent:
      loadRecent();
      break;
    case Tab::Books:
      loadBooks();
      break;
    case Tab::Files:
      loadFiles();
      break;
    case Tab::Saved:
      loadSaved();
      break;
  }
}

void LibraryActivity::loadRecent() {
  const auto& books = RECENT_BOOKS.getBooks();
  entries.reserve(books.size());
  for (const RecentBook& book : books) {
    if (RecentBooksStore::isMissing(book)) continue;
    Entry e;
    e.path = book.path;
    e.title = book.title.empty() ? stem(book.path) : book.title;
    e.detail = book.author;
    e.value = home::bookKind(book.path);
    const float progress = FsHelpers::hasEpubExtension(book.path) ? RecentBookProgress::loadCachedEpubPercent(book)
                                                                  : RecentBookProgress::loadPercent(book);
    if (progress >= 0.0f) e.value.append(" ").append(RecentBookProgress::formatPercent(progress));
    entries.push_back(std::move(e));
  }
}

void LibraryActivity::scanDir(const std::string& dir, const int depth) {
  auto root = Storage.open(dir.c_str());
  if (!root || !root.isDirectory()) {
    LOG_ERR("VKLIB", "Cannot open %s", dir.c_str());
    return;
  }
  std::vector<std::string> subdirs;
  for (auto file = root.openNextFile(); file; file = root.openNextFile()) {
    file.getName(nameBuf, sizeof(nameBuf));
    const bool isDir = file.isDirectory();
    const uint32_t added = isDir ? 0 : std::max(file.creationTime(), file.modificationTime());
    file.close();
    if (isDir) {
      if (!hiddenDir(nameBuf) && depth < kMaxDepth) subdirs.push_back(join(dir, nameBuf));
      continue;
    }
    if (!isBook(nameBuf)) continue;
    if (entries.size() >= kMaxBooks) {
      truncated = true;
      break;
    }
    Entry e;
    e.path = join(dir, nameBuf);
    e.title = stem(nameBuf);
    e.detail = dir;
    e.added = added;
    e.value = home::bookKind(e.path);
    entries.push_back(std::move(e));
  }
  root.close();
  for (const auto& sub : subdirs) {
    if (truncated) break;
    scanDir(sub, depth + 1);
  }
}

void LibraryActivity::loadBooks() {
  entries.reserve(64);
  scanDir("/", 0);
  // Newest first, so a book just copied or downloaded is at the top.
  std::sort(entries.begin(), entries.end(), [](const Entry& a, const Entry& b) {
    if (a.added != b.added) return a.added > b.added;
    return strcasecmp(a.title.c_str(), b.title.c_str()) < 0;
  });
}

void LibraryActivity::loadFiles() {
  auto root = Storage.open(cwd.c_str());
  if (!root || !root.isDirectory()) {
    LOG_ERR("VKLIB", "Cannot open %s", cwd.c_str());
    cwd = "/";
    return;
  }
  entries.reserve(32);
  for (auto file = root.openNextFile(); file; file = root.openNextFile()) {
    file.getName(nameBuf, sizeof(nameBuf));
    const bool isDir = file.isDirectory();
    file.close();
    if (nameBuf[0] == '.') continue;
    if (entries.size() >= kMaxBooks) {
      truncated = true;
      break;
    }
    Entry e;
    e.dir = isDir;
    e.path = join(cwd, nameBuf);
    e.title = nameBuf;
    e.value = isDir ? tr(STR_VK_FOLDER) : (isBook(nameBuf) ? home::bookKind(nameBuf) : "");
    entries.push_back(std::move(e));
  }
  root.close();
  std::sort(entries.begin(), entries.end(), [](const Entry& a, const Entry& b) {
    if (a.dir != b.dir) return a.dir;
    return strcasecmp(a.title.c_str(), b.title.c_str()) < 0;
  });
}

void LibraryActivity::loadSaved() {
  std::vector<BookmarkedBookEntry> books;
  BookmarkStore::getAllBookmarkedBooks(books);
  entries.reserve(books.size());
  for (const auto& b : books) {
    Entry e;
    e.path = b.bookPath;
    e.type = b.bookType;
    e.title = b.bookTitle.empty() ? stem(b.bookPath) : b.bookTitle;
    e.detail = b.bookAuthor;
    char count[32];
    std::snprintf(count, sizeof(count), tr(STR_VK_BOOKMARK_COUNT_FORMAT), static_cast<int>(b.count));
    e.value = count;
    entries.push_back(std::move(e));
  }
}

void LibraryActivity::switchTab(const int next) {
  tab = static_cast<Tab>((next + kTabCount) % kTabCount);
  load();
  requestUpdate();
}

void LibraryActivity::page(const int dir) {
  const int rows = layout().rows;
  const int maxTop = std::max(0, static_cast<int>(entries.size()) - rows);
  const int next = std::clamp(top + dir * rows, 0, maxTop);
  if (next == top) return;
  top = next;
  if (selected >= 0) selected = top;
  requestUpdate();
}

void LibraryActivity::activate(const int index) {
  if (index < 0 || index >= static_cast<int>(entries.size())) return;
  const Entry& e = entries[index];
  if (e.dir) {
    cwd = e.path;
    load();
    requestUpdate();
    return;
  }
  if (tab == Tab::Saved) {
    openBookmarks(e);
    return;
  }
  if (isBook(e.path)) activityManager.goToReader(e.path);
}

void LibraryActivity::openBookmarks(const Entry& entry) {
  if (!BOOKMARKS.loadForBook(entry.path, entry.title, entry.detail, entry.type)) {
    LOG_ERR("VKLIB", "Failed to load bookmarks");
    return;
  }
  auto list = makeUniqueNoThrow<EpubReaderBookmarkListActivity>(renderer, mappedInput);
  if (!list) {
    LOG_ERR("VKLIB", "OOM: bookmark list");
    return;
  }
  const std::string path = entry.path;
  startActivityForResult(std::move(list), [this, path](const ActivityResult& result) {
    const auto* bm = result.isCancelled ? nullptr : std::get_if<BookmarkResult>(&result.data);
    if (!bm) {
      requestUpdate();
      return;
    }
    APP_STATE.pendingBookmarkSpine = bm->spineIndex;
    APP_STATE.pendingBookmarkProgress = bm->progress;
    APP_STATE.pendingBookmarkParagraphIndex = bm->paragraphIndex;
    APP_STATE.pendingClippingIndex = UINT16_MAX;
    APP_STATE.saveToFile();
    activityManager.goToReader(path);
  });
}

void LibraryActivity::loop() {
  using B = MappedInputManager::Button;
  const Layout l = layout();
  const int count = static_cast<int>(entries.size());

  const bool backTap = [&] {
    int x = 0, y = 0;
    return mappedInput.hasTouchHardware() && mappedInput.wasScreenTapped(x, y) && headerBackTapped(renderer, x, y);
  }();
  if (backTap || mappedInput.wasReleased(B::Back)) {
    if (tab == Tab::Files && cwd != "/") {
      const size_t slash = cwd.find_last_of('/');
      cwd = slash == 0 ? "/" : cwd.substr(0, slash);
      load();
      requestUpdate();
      return;
    }
    finish();
    return;
  }

  int x = 0, y = 0;
  if (mappedInput.wasScreenTapped(x, y)) {
    if (l.tabs.contains(x, y)) {
      switchTab((x - l.tabs.x) * kTabCount / l.tabs.w);
      return;
    }
    if (y >= l.listTop) {
      const int row = (y - l.listTop) / l.rowH;
      if (row < l.rows) activate(top + row);
    }
    return;
  }
  switch (mappedInput.wasSwipe()) {
    case MappedInputManager::SwipeDir::Up:
      page(1);
      return;
    case MappedInputManager::SwipeDir::Down:
      page(-1);
      return;
    case MappedInputManager::SwipeDir::Left:
      switchTab(static_cast<int>(tab) + 1);
      return;
    case MappedInputManager::SwipeDir::Right:
      switchTab(static_cast<int>(tab) - 1);
      return;
    default:
      break;
  }

  if (mappedInput.wasReleased(B::Confirm)) {
    activate(selected < 0 ? top : selected);
    return;
  }
  if (mappedInput.wasPressed(B::Left) || mappedInput.wasPressed(B::Right)) {
    switchTab(static_cast<int>(tab) + (mappedInput.wasPressed(B::Left) ? -1 : 1));
    return;
  }
  if ((mappedInput.wasPressed(B::Up) || mappedInput.wasPressed(B::Down)) && count > 0) {
    const int dir = mappedInput.wasPressed(B::Up) ? -1 : 1;
    selected = selected < 0 ? top : (selected + dir + count) % count;
    if (selected < top) top = selected;
    if (selected >= top + l.rows) top = selected - l.rows + 1;
    requestUpdate();
  }
}

void LibraryActivity::render(RenderLock&&) {
  renderer.clearScreen();
  const Layout l = layout();
  const int count = static_cast<int>(entries.size());
  const int pages = std::max(1, (count + l.rows - 1) / l.rows);
  char status[48];
  if (tab == Tab::Files && cwd != "/") {
    // Inside a folder the status names it instead of the page.
    std::snprintf(status, sizeof(status), "%s", cwd.c_str() + cwd.find_last_of('/') + 1);
  } else {
    std::snprintf(status, sizeof(status), "%d / %d", top / l.rows + 1, pages);
  }
  drawHeader(renderer, mappedInput, tr(STR_LIBRARY), status);

  // Boxed tabs: one outline split evenly, the current tab filled.
  renderer.drawRect(l.tabs.x, l.tabs.y, l.tabs.w, l.tabs.h, 2, true);
  for (int i = 0; i < kTabCount; ++i) {
    const int x0 = l.tabs.x + l.tabs.w * i / kTabCount;
    const int x1 = l.tabs.x + l.tabs.w * (i + 1) / kTabCount;
    const Box cell{x0, l.tabs.y, x1 - x0, l.tabs.h};
    const bool current = i == static_cast<int>(tab);
    if (current) renderer.fillRect(cell.x, cell.y, cell.w, cell.h, true);
    if (i > 0) renderer.drawLine(x0, l.tabs.y, x0, l.tabs.bottom() - 1, 2, true);
    centeredIn(renderer, UI_10_FONT_ID, cell, I18n::getInstance().get(tabName(i)), !current,
               current ? EpdFontFamily::BOLD : EpdFontFamily::REGULAR);
  }

  if (count == 0) {
    static constexpr StrId kEmpty[] = {StrId::STR_VK_EMPTY_RECENT, StrId::STR_VK_EMPTY_BOOKS, StrId::STR_VK_EMPTY_FILES,
                                       StrId::STR_NO_BOOKMARKS};
    paragraph(renderer, UI_10_FONT_ID, l.tabs.x + 10, l.listTop + 10, l.tabs.w - 20,
              I18n::getInstance().get(kEmpty[static_cast<int>(tab)]), 4);
  }
  for (int r = 0; r < l.rows && top + r < count; ++r) {
    const Entry& e = entries[top + r];
    const Box row{l.tabs.x, l.listTop + r * l.rowH, l.tabs.w, l.rowH};
    std::string title = e.dir ? e.title + "/" : e.title;
    drawRow(renderer, row, title.c_str(), e.detail.c_str(), e.value.c_str(), top + r == selected);
  }
  drawHints(renderer, mappedInput, tr(STR_OPEN), tr(STR_DIR_LEFT), tr(STR_DIR_RIGHT));
  renderer.displayBuffer();
}

}  // namespace vaachak
