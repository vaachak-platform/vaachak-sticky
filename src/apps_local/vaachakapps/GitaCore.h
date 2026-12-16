// Daily Bhagavad Gita quote: the rows of /VAACHAK/APPS/BGQUOTE/QUOTES.TXT
// (the file Vaachak OS reads on the X4) and the day's pick, which is the same
// one the X4 shows: the row at (day of the year, from 0) modulo the row count.
// Freestanding C++17 for host-tests.
#pragma once
#include <string>
#include <vector>

namespace gita {

inline constexpr const char* kQuotesPath = "/VAACHAK/APPS/BGQUOTE/QUOTES.TXT";

struct Quote {
  std::string reference;
  std::string text;
};

inline std::string trim(const std::string& s) {
  size_t a = 0, b = s.size();
  while (a < b && (s[a] == ' ' || s[a] == '\t' || s[a] == '\r' || s[a] == '\n')) a++;
  while (b > a && (s[b - 1] == ' ' || s[b - 1] == '\t' || s[b - 1] == '\r' || s[b - 1] == '\n')) b--;
  return s.substr(a, b - a);
}

// "ordinal|reference|quote". A row with only "reference|quote" is taken too;
// comments, blanks and rows without a quote are skipped.
inline std::vector<Quote> parse(const std::vector<std::string>& lines) {
  std::vector<Quote> out;
  for (const auto& raw : lines) {
    const std::string line = trim(raw);
    if (line.empty() || line[0] == '#') continue;
    std::vector<std::string> parts;
    size_t start = 0;
    while (true) {
      const size_t bar = line.find('|', start);
      if (bar == std::string::npos) {
        parts.push_back(trim(line.substr(start)));
        break;
      }
      parts.push_back(trim(line.substr(start, bar - start)));
      start = bar + 1;
      if (parts.size() == 2) {  // the quote may itself hold a bar
        parts.push_back(trim(line.substr(start)));
        break;
      }
    }
    Quote q;
    if (parts.size() >= 3) {
      q.reference = parts[1];
      q.text = parts[2];
    } else if (parts.size() == 2) {
      q.reference = parts[0];
      q.text = parts[1];
    }
    if (!q.text.empty()) out.push_back(q);
  }
  return out;
}

inline const std::vector<Quote>& builtin() {
  static const std::vector<Quote> q = {
      {"Bhagavad Gita 2.47", "Focus on your action, not on attachment to the result."},
      {"Bhagavad Gita 2.48", "Remain steady in success and failure; this balance is yoga."},
      {"Bhagavad Gita 6.5", "Lift yourself by your own mind; do not let the mind pull you down."},
      {"Bhagavad Gita 6.35", "Practice and detachment make even a restless mind steady."},
      {"Bhagavad Gita 12.15",
       "Live so the world is not disturbed by you, and you are not disturbed by the world."},
  };
  return q;
}

inline int pick(int dayOfYear, int count) {
  if (count <= 0) return 0;
  if (dayOfYear < 0) dayOfYear = 0;
  return dayOfYear % count;
}

// Greedy word wrap by measured width; a word wider than the line gets a line
// of its own rather than being cut.
template <typename Measure>
std::vector<std::string> wrap(const std::string& text, int maxWidth, Measure width) {
  std::vector<std::string> lines;
  std::string line;
  size_t i = 0;
  while (i < text.size()) {
    while (i < text.size() && text[i] == ' ') i++;
    size_t j = i;
    while (j < text.size() && text[j] != ' ') j++;
    if (j == i) break;
    const std::string word = text.substr(i, j - i);
    const std::string candidate = line.empty() ? word : line + " " + word;
    if (!line.empty() && width(candidate.c_str()) > maxWidth) {
      lines.push_back(line);
      line = word;
    } else {
      line = candidate;
    }
    i = j;
  }
  if (!line.empty()) lines.push_back(line);
  return lines;
}

}  // namespace gita
