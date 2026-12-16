// Host tests for Today's SD file parsing. Run: host-tests/today/run.sh
#include <strings.h>

#include <cassert>
#include <cstdio>

#include "TodayCore.h"

using namespace today;

static int checks = 0;
#define CHECK(c)                                                        \
  do {                                                                  \
    ++checks;                                                           \
    if (!(c)) {                                                         \
      std::fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); \
      return 1;                                                         \
    }                                                                   \
  } while (0)

int main() {
  // Weekdays
  CHECK(weekday({2026, 12, 16}) == 3);  // Wednesday
  CHECK(weekday({2026, 1, 1}) == 4);    // Thursday
  CHECK(weekday({2024, 2, 29}) == 4);   // Thursday, leap day

  // Mantra: matched by weekday name, case-insensitive, comments skipped
  const std::vector<std::string> mantras = {"# comment", "Monday|Om Namah Shivaya|A steady mind.",
                                            "wednesday | Asato Ma Sadgamaya | Move from the unreal to the real.\r"};
  Mantra m;
  CHECK(mantraFor(mantras, 3, m));
  CHECK(m.mantra == "Asato Ma Sadgamaya");
  CHECK(m.meaning == "Move from the unreal to the real.");
  CHECK(!mantraFor(mantras, 5, m));
  CHECK(builtinMantra(0).mantra == "Gayatri Mantra");
  CHECK(builtinMantra(1).mantra == "Om Namah Shivaya");

  // Panchang: the line for the exact date
  const std::vector<std::string> panchang = {"2026-05-11|Krishna Ashtami|Shravana|Good day for reading.",
                                             "2026-05-12|Krishna Navami|Dhanishta|Keep plans simple."};
  Panchang p;
  CHECK(panchangFor(panchang, {2026, 5, 12}, p));
  CHECK(p.tithi == "Krishna Navami" && p.nakshatra == "Dhanishta" && p.note == "Keep plans simple.");
  CHECK(!panchangFor(panchang, {2026, 5, 13}, p));

  // Calendar: both line shapes, past dates skipped, soonest first, capped
  std::vector<Event> events;
  addEvents({"# Format: YYYY-MM-DD|Category|Title|Detail", "2026-01-14|Hindu|Makara Sankranti|Sun enters Makara",
             "2026-12-31|Year Review|Review the year.", "2026-12-20|Hindu|Late event|x", "bad line"},
            {2026, 6, 1}, events);
  CHECK(events.size() == 2);
  CHECK(events[0].title == "Late event" && events[0].category == "Hindu");
  CHECK(events[1].title == "Year Review" && events[1].category.empty() && events[1].detail == "Review the year.");
  std::vector<std::string> many;
  for (int d = 28; d >= 1; --d) {
    char line[64];
    std::snprintf(line, sizeof(line), "2026-07-%02d|Event %d|", d, d);
    many.push_back(line);
  }
  addEvents(many, {2026, 6, 1}, events);
  CHECK(events.size() == kMaxEvents);
  CHECK(events[0].date.key() == 20260701);
  for (size_t i = 1; i < events.size(); ++i) CHECK(events[i - 1].date.key() <= events[i].date.key());

  // Dates
  Date d;
  CHECK(parseDate("2026-02-03", d) && d.key() == 20260203);
  CHECK(!parseDate("2026-13-01", d));
  CHECK(!parseDate("26-1-1", d));

  std::printf("today: %d checks, 0 failed\n", checks);
  return 0;
}
