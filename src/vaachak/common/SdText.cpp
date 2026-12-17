#include "SdText.h"

#include <HalClock.h>
#include <HalStorage.h>
#include <Logging.h>

#include <cstdio>

#include "CrossPointSettings.h"

namespace vaachak {

namespace {
constexpr char kSaveDir[] = "/.crosspoint/vaachak";
}

std::vector<std::string> readLines(const char* path, const size_t cap) {
  // Streamed in small chunks: a whole-file read needs one contiguous block as
  // large as the file, which internal RAM often cannot give, and then the
  // file reads as missing. Lines are kept one by one instead.
  std::vector<std::string> lines;
  HalFile file;
  if (!Storage.exists(path) || !Storage.openFileForRead("VAACHAK", path, file)) return lines;
  char chunk[256];
  std::string line;
  size_t total = 0;
  int n = 0;
  while (total < cap && (n = file.read(chunk, sizeof(chunk))) > 0) {
    total += static_cast<size_t>(n);
    for (int i = 0; i < n; ++i) {
      if (chunk[i] == '\n') {
        lines.push_back(std::move(line));
        line.clear();
      } else {
        line.push_back(chunk[i]);
      }
    }
  }
  if (!line.empty()) lines.push_back(std::move(line));
  if (total >= cap) LOG_ERR("VAACHAK", "Read only the first %u bytes of %s", static_cast<unsigned>(cap), path);
  file.close();
  return lines;
}

bool localDate(int& year, int& month, int& day) {
  year = 2026;
  month = 1;
  day = 1;
  char buf[16];
  if (!halClock.formatDate(buf, sizeof(buf), SETTINGS.clockUtcOffsetQ, HalClock::YEAR_MONTH_DAY_NUMERIC, '-')) {
    return false;
  }
  int y = 0, m = 0, d = 0;
  if (std::sscanf(buf, "%d-%d-%d", &y, &m, &d) != 3 || y < 2020 || m < 1 || m > 12 || d < 1 || d > 31) return false;
  year = y;
  month = m;
  day = d;
  return true;
}

int dayOfYear(const int year, const int month, const int day) {
  static constexpr int kBefore[12] = {0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334};
  const bool leap = (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
  int n = kBefore[(month - 1) % 12] + day - 1;
  if (leap && month > 2) ++n;
  return n;
}

bool loadBlob(const char* name, void* data, const size_t size) {
  char path[64];
  std::snprintf(path, sizeof(path), "%s/%s", kSaveDir, name);
  FsFile file;
  if (!Storage.openFileForRead("VAACHAK", path, file)) return false;
  const bool ok = file.size() == size && file.read(static_cast<uint8_t*>(data), size) == static_cast<int>(size);
  file.close();
  return ok;
}

bool saveBlob(const char* name, const void* data, const size_t size) {
  char path[64];
  Storage.mkdir(kSaveDir);
  std::snprintf(path, sizeof(path), "%s/%s", kSaveDir, name);
  FsFile file;
  if (!Storage.openFileForWrite("VAACHAK", path, file)) {
    LOG_ERR("VAACHAK", "Cannot write %s", path);
    return false;
  }
  const bool ok = file.write(static_cast<const uint8_t*>(data), size) == size;
  file.close();
  if (!ok) LOG_ERR("VAACHAK", "Short write to %s", path);
  return ok;
}

}  // namespace vaachak
