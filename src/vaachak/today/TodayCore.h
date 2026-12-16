#pragma once
// Today: Vaachak's daily mantra, Panchang and calendar, read from the same
// SD files Vaachak OS uses on the X4, so one card works on both:
//
//   /VAACHAK/APPS/MANTRA/MANTRAS.TXT        Weekday|Mantra|Meaning
//   /VAACHAK/APPS/PANCHANG/DATA/Y<year>.TXT YYYY-MM-DD|Tithi|Nakshatra|Note
//   /VAACHAK/APPS/CALENDAR/*.TXT            YYYY-MM-DD|Category|Title|Detail
//                                           or YYYY-MM-DD|Title|Detail
//
// Lines starting with # are comments. Pure parsing, no SD or UI, so the host
// tests in host-tests/today can run it.

#include <strings.h>

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace today {

constexpr const char* kMantraPath = "/VAACHAK/APPS/MANTRA/MANTRAS.TXT";
constexpr const char* kPanchangDir = "/VAACHAK/APPS/PANCHANG/DATA";
constexpr const char* kCalendarDir = "/VAACHAK/APPS/CALENDAR";
constexpr size_t kMaxEvents = 6;

struct Date {
  int year = 0, month = 0, day = 0;
  int key() const { return year * 10000 + month * 100 + day; }
};

struct Mantra {
  std::string mantra, meaning;
};

struct Panchang {
  std::string tithi, nakshatra, note;
};

struct Event {
  Date date;
  std::string category, title, detail;
};

// Splits a line on '|', trimming spaces and a trailing CR.
inline std::vector<std::string> fields(const std::string& line) {
  std::vector<std::string> out;
  size_t start = 0;
  while (true) {
    size_t end = line.find('|', start);
    std::string f = line.substr(start, end == std::string::npos ? std::string::npos : end - start);
    while (!f.empty() && (f.back() == ' ' || f.back() == '\r' || f.back() == '\n')) f.pop_back();
    size_t lead = 0;
    while (lead < f.size() && f[lead] == ' ') ++lead;
    out.push_back(f.substr(lead));
    if (end == std::string::npos) break;
    start = end + 1;
  }
  return out;
}

inline bool comment(const std::string& line) {
  size_t i = 0;
  while (i < line.size() && (line[i] == ' ' || line[i] == '\t')) ++i;
  return i >= line.size() || line[i] == '#' || line[i] == '\r';
}

inline bool parseDate(const std::string& s, Date& d) {
  return s.size() == 10 && s[4] == '-' && s[7] == '-' &&
         std::sscanf(s.c_str(), "%4d-%2d-%2d", &d.year, &d.month, &d.day) == 3 && d.month >= 1 && d.month <= 12 &&
         d.day >= 1 && d.day <= 31;
}

// 0 = Sunday ... 6 = Saturday (Sakamoto's method).
inline int weekday(const Date& d) {
  static constexpr int t[] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
  int y = d.year - (d.month < 3 ? 1 : 0);
  return (y + y / 4 - y / 100 + y / 400 + t[d.month - 1] + d.day) % 7;
}

inline const char* weekdayName(int w) {
  static constexpr const char* names[] = {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"};
  return names[w % 7];
}

// The mantra for a weekday from MANTRAS.TXT lines; false when none matches.
inline bool mantraFor(const std::vector<std::string>& lines, int wd, Mantra& out) {
  const char* name = weekdayName(wd);
  for (const auto& line : lines) {
    if (comment(line)) continue;
    auto f = fields(line);
    if (f.size() >= 2 && strcasecmp(f[0].c_str(), name) == 0) {
      out.mantra = f[1];
      out.meaning = f.size() >= 3 ? f[2] : "";
      return true;
    }
  }
  return false;
}

// Built in, for a card without MANTRAS.TXT: the same seven lines Vaachak OS ships.
inline Mantra builtinMantra(int wd) {
  static constexpr const char* m[7][2] = {
      {"Gayatri Mantra", "Let wisdom illuminate the day."},
      {"Om Namah Shivaya", "A steady mind turns every page into practice."},
      {"Om Shanti Shanti Shanti", "Peace in thought, word, and action."},
      {"Asato Ma Sadgamaya", "Move from the unreal to the real."},
      {"Lokah Samastah Sukhino Bhavantu", "May all beings be happy and free."},
      {"Om Gam Ganapataye Namaha", "Begin each task with clarity."},
      {"Om Namo Bhagavate Vasudevaya", "Let devotion steady the mind."},
  };
  return {m[wd % 7][0], m[wd % 7][1]};
}

// Today's entry from a Y<year>.TXT; false when the day is not listed.
inline bool panchangFor(const std::vector<std::string>& lines, const Date& day, Panchang& out) {
  for (const auto& line : lines) {
    if (comment(line)) continue;
    auto f = fields(line);
    Date d;
    if (f.size() >= 2 && parseDate(f[0], d) && d.key() == day.key()) {
      out.tithi = f[1];
      out.nakshatra = f.size() >= 3 ? f[2] : "";
      out.note = f.size() >= 4 ? f[3] : "";
      return true;
    }
  }
  return false;
}

// Adds calendar events on or after `from` to `events`, keeping the soonest
// kMaxEvents in date order.
inline void addEvents(const std::vector<std::string>& lines, const Date& from, std::vector<Event>& events) {
  for (const auto& line : lines) {
    if (comment(line)) continue;
    auto f = fields(line);
    Event e;
    if (f.size() < 2 || !parseDate(f[0], e.date) || e.date.key() < from.key()) continue;
    if (f.size() >= 4) {
      e.category = f[1];
      e.title = f[2];
      e.detail = f[3];
    } else {
      e.title = f[1];
      e.detail = f.size() >= 3 ? f[2] : "";
    }
    if (e.title.empty()) continue;
    size_t at = 0;
    while (at < events.size() && events[at].date.key() <= e.date.key()) ++at;
    if (at >= kMaxEvents) continue;
    events.insert(events.begin() + static_cast<long>(at), std::move(e));
    if (events.size() > kMaxEvents) events.pop_back();
  }
}

}  // namespace today
