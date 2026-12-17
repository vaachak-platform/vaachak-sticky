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
// True when a line (minus a UTF-8 BOM) starts with `prefix`; copies it to `out`.
bool lineMatches(const char* line, size_t len, const char* prefix, size_t prefixLen, std::string& out) {
  if (len >= 3 && std::memcmp(line, "\xEF\xBB\xBF", 3) == 0) {
    line += 3;
    len -= 3;
  }
  if (len < prefixLen || std::memcmp(line, prefix, prefixLen) != 0) return false;
  out.assign(line, len);
  return true;
}

// Streams `path` in small chunks and returns the first line starting with
// `prefix` (the "YYYY-MM-DD" key). Fixed buffers, so file size does not matter.
bool findLine(const char* path, const char* prefix, std::string& out) {
  HalFile file;
  if (!Storage.exists(path) || !Storage.openFileForRead("PANCH", path, file)) return false;
  const size_t prefixLen = std::strlen(prefix);
  char chunk[256];
  char line[320] = {};
  size_t len = 0;
  bool overflow = false;
  bool found = false;
  int n = file.read(chunk, sizeof(chunk));
  while (n > 0 && !found) {
    for (int i = 0; i < n; ++i) {
      if (chunk[i] != '\n') {
        if (len < sizeof(line)) {
          line[len++] = chunk[i];
        } else {
          overflow = true;
        }
        continue;
      }
      found = !overflow && lineMatches(line, len, prefix, prefixLen, out);
      len = 0;
      overflow = false;
      if (found) break;
    }
    if (!found) n = file.read(chunk, sizeof(chunk));
  }
  // The last line may have no newline.
  if (!found && !overflow) found = lineMatches(line, len, prefix, prefixLen, out);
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
