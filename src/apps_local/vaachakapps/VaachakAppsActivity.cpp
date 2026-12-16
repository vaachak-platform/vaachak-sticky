#include "VaachakAppsActivity.h"

#include <HalClock.h>
#include <HalStorage.h>

#include <cstdio>
#include <ctime>
#include <string>
#include <vector>

#include "../toyboxgames/common/ToyboxBridge.h"
#include "tool_gita.h"
#include "tool_units.h"

namespace {
constexpr size_t kFileCap = 32 * 1024;

std::vector<std::string> readLines(const char* path, bool* found = nullptr) {
  std::vector<std::string> lines;
  std::string text;
  const bool ok = Storage.exists(path) && Storage.readFileToString("VAPPS", path, kFileCap, text);
  if (found) *found = ok;
  if (!ok) return lines;
  size_t start = 0;
  while (start <= text.size()) {
    size_t end = text.find('\n', start);
    if (end == std::string::npos) end = text.size();
    lines.push_back(text.substr(start, end - start));
    start = end + 1;
  }
  return lines;
}
}  // namespace

std::unique_ptr<Activity> UnitsActivity::create(GfxRenderer& renderer, MappedInputManager& mappedInput) {
  auto custom = units::parseCustom(readLines(units::kUnitsPath));
  return std::unique_ptr<Activity>(new (std::nothrow) toyboxport::ToyboxAppActivity(
      renderer, mappedInput, "Unit Converter", "va_units",
      std::unique_ptr<ToolApp>(new (std::nothrow) UnitsTool(std::move(custom)))));
}

std::unique_ptr<Activity> GitaQuoteActivity::create(GfxRenderer& renderer, MappedInputManager& mappedInput) {
  bool found = false;
  auto quotes = gita::parse(readLines(gita::kQuotesPath, &found));
  struct tm now{};
  int day = 0;
  std::string label;
  if (halClock.localTime(now) && now.tm_year >= 120) {
    day = now.tm_yday;
    char b[32];
    std::strftime(b, sizeof(b), "%A, %d %B", &now);
    label = b;
  }
  const bool fromFile = found && !quotes.empty();
  return std::unique_ptr<Activity>(new (std::nothrow) toyboxport::ToyboxAppActivity(
      renderer, mappedInput, "Gita Quote", "va_gita",
      std::unique_ptr<ToolApp>(new (std::nothrow) GitaTool(std::move(quotes), day, fromFile, label))));
}
