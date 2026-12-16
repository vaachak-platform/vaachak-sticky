#include "PanchangLookup.h"

#include <HalStorage.h>
#include <Logging.h>
#include <strings.h>

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace vaachak {

namespace {
// Streams `path` in small chunks and returns the first line starting with
// `prefix` (the "YYYY-MM-DD" key). Fixed buffers, so file size does not matter.
bool findLine(const char* path, const char* prefix, std::string& out) {
  HalFile file;
  if (!Storage.exists(path) || !Storage.openFileForRead("PANCH", path, file)) return false;
  const size_t prefixLen = std::strlen(prefix);
  char chunk[256];
  char line[320];
  size_t len = 0;
  bool overflow = false;
  bool found = false;
  const auto check = [&]() {
    const char* start = line;
    size_t used = len;
    if (used >= 3 && std::memcmp(start, "\xEF\xBB\xBF", 3) == 0) {  // UTF-8 BOM on the first line
      start += 3;
      used -= 3;
    }
    if (!overflow && used >= prefixLen && std::memcmp(start, prefix, prefixLen) == 0) {
      out.assign(start, used);
      found = true;
    }
    len = 0;
    overflow = false;
  };
  int n = 0;
  while (!found && (n = file.read(chunk, sizeof(chunk))) > 0) {
    for (int i = 0; i < n && !found; ++i) {
      const char c = chunk[i];
      if (c == '\n') {
        check();
      } else if (len < sizeof(line)) {
        line[len++] = c;
      } else {
        overflow = true;
      }
    }
  }
  if (!found) check();  // last line without a newline
  file.close();
  return found;
}

bool parseInto(const std::string& line, const today::Date& day, today::Panchang& out) {
  std::vector<std::string> lines{line};
  return today::panchangFor(lines, day, out);
}
}  // namespace

bool findPanchang(const today::Date& day, today::Panchang& out) {
  char key[16];
  std::snprintf(key, sizeof(key), "%04d-%02d-%02d", day.year, day.month, day.day);
  char path[64];
  std::snprintf(path, sizeof(path), "%s/Y%04d.TXT", today::kPanchangDir, day.year);
  std::string line;
  if (findLine(path, key, line) && parseInto(line, day, out)) return true;

  for (const auto& name : Storage.listFiles(today::kPanchangDir, 32)) {
    const size_t n = name.length();
    if (n <= 4 || strcasecmp(name.c_str() + n - 4, ".TXT") != 0) continue;
    const std::string file = std::string(today::kPanchangDir) + "/" + name.c_str();
    if (file == path) continue;
    if (findLine(file.c_str(), key, line) && parseInto(line, day, out)) return true;
  }
  LOG_INF("PANCH", "No Panchang entry for %s", key);
  return false;
}

}  // namespace vaachak
