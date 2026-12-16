// Unit Converter rules: the built-in unit tables, the custom rows read from
// /VAACHAK/APPS/UNITS/UNITS.TXT (the same file Vaachak OS reads on the X4),
// the typed value and the conversions. Freestanding C++17 so host-tests can
// run it without the device.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace units {

inline constexpr const char* kUnitsPath = "/VAACHAK/APPS/UNITS/UNITS.TXT";

struct Unit {
  const char* name;
  double toBase;  // multiply by this to reach the category's base unit
};

struct Category {
  const char* name;
  const Unit* units;
  int count;
  bool temperature;  // offsets, not just factors
};

inline constexpr Unit kLength[] = {{"m", 1.0},     {"km", 1000.0}, {"cm", 0.01},   {"mm", 0.001},
                                   {"in", 0.0254}, {"ft", 0.3048}, {"yd", 0.9144}, {"mi", 1609.344}};
inline constexpr Unit kWeight[] = {
    {"kg", 1.0}, {"g", 0.001}, {"lb", 0.45359237}, {"oz", 0.028349523125}, {"tola", 0.0116638}};
inline constexpr Unit kTemp[] = {{"C", 1.0}, {"F", 1.0}, {"K", 1.0}};
inline constexpr Unit kVolume[] = {{"L", 1.0},           {"mL", 0.001},           {"cup", 0.2365882365},
                                   {"gal", 3.785411784}, {"tbsp", 0.01478676478}, {"tsp", 0.00492892159}};
inline constexpr Unit kSpeed[] = {{"km/h", 1.0 / 3.6}, {"mph", 0.44704}, {"m/s", 1.0}, {"knot", 0.514444}};
inline constexpr Unit kData[] = {{"B", 1.0}, {"KB", 1024.0}, {"MB", 1048576.0}, {"GB", 1073741824.0}};

inline constexpr Category kCategories[] = {
    {"Length", kLength, 8, false}, {"Weight", kWeight, 5, false}, {"Temp", kTemp, 3, true},
    {"Volume", kVolume, 6, false}, {"Speed", kSpeed, 4, false},   {"Data", kData, 4, false},
};
inline constexpr int kBuiltinCount = 6;
inline constexpr int kMaxCustom = 7;

// One UNITS.TXT row, "cm_to_in|0.3937008": the value times the factor.
struct Custom {
  std::string from, to;
  double factor = 1.0;
};

inline std::string trim(const std::string& s) {
  size_t a = 0, b = s.size();
  while (a < b && (s[a] == ' ' || s[a] == '\t' || s[a] == '\r')) a++;
  while (b > a && (s[b - 1] == ' ' || s[b - 1] == '\t' || s[b - 1] == '\r')) b--;
  return s.substr(a, b - a);
}

// Rows that do not parse (comments, blanks, a factor that is not a number)
// are skipped, so a hand-edited file never stops the app.
inline std::vector<Custom> parseCustom(const std::vector<std::string>& lines) {
  std::vector<Custom> out;
  for (const auto& raw : lines) {
    const std::string line = trim(raw);
    if (line.empty() || line[0] == '#') continue;
    const size_t bar = line.find('|');
    if (bar == std::string::npos) continue;
    const std::string name = trim(line.substr(0, bar));
    const std::string num = trim(line.substr(bar + 1));
    if (name.empty() || num.empty()) continue;
    char* end = nullptr;
    const double f = std::strtod(num.c_str(), &end);
    if (end == num.c_str() || !std::isfinite(f)) continue;
    Custom c;
    const size_t to = name.find("_to_");
    if (to != std::string::npos) {
      c.from = name.substr(0, to);
      c.to = name.substr(to + 4);
    } else {
      c.from = name;
      c.to = "";
    }
    c.factor = f;
    out.push_back(c);
    if ((int)out.size() >= kMaxCustom) break;
  }
  return out;
}

inline double toBase(const Category& cat, int unit, double v) {
  if (!cat.temperature) return v * cat.units[unit].toBase;
  if (unit == 1) return (v - 32.0) * 5.0 / 9.0;  // F
  if (unit == 2) return v - 273.15;              // K
  return v;                                      // C
}
inline double fromBase(const Category& cat, int unit, double v) {
  if (!cat.temperature) return v / cat.units[unit].toBase;
  if (unit == 1) return v * 9.0 / 5.0 + 32.0;
  if (unit == 2) return v + 273.15;
  return v;
}
inline double convert(const Category& cat, int from, int to, double v) {
  return fromBase(cat, to, toBase(cat, from, v));
}

// Up to seven significant digits, without trailing zeros: "3.28084", "1000",
// "0.0001", and an exponent only for the very large or very small.
inline std::string format(double v) {
  if (!std::isfinite(v)) return "-";
  if (std::fabs(v) < 1e-12) v = 0.0;
  char b[32];
  std::snprintf(b, sizeof(b), "%.7g", v);
  std::string s = b;
  if (s.find('e') == std::string::npos && s.find('.') != std::string::npos) {
    while (!s.empty() && s.back() == '0') s.pop_back();
    if (!s.empty() && s.back() == '.') s.pop_back();
  }
  if (s == "-0") s = "0";
  return s;
}

// The number being typed, as text, so "0." and "12.50" show while typing.
struct Entry {
  std::string text = "1";
  bool fresh = false;  // the value came from a conversion: the next digit starts anew

  double value() const {
    if (text.empty() || text == "-" || text == "." || text == "-.") return 0.0;
    return std::strtod(text.c_str(), nullptr);
  }
  // 0-9, '.', 'D' delete, 'C' clear, 'N' negate. False when the key did nothing.
  bool key(char k) {
    if (fresh && ((k >= '0' && k <= '9') || k == '.')) text = "0";
    fresh = false;
    if (k >= '0' && k <= '9') {
      if (digits() >= 12) return false;
      if (text == "0") text.clear();
      if (text == "-0") text = "-";
      text.push_back(k);
      return true;
    }
    if (k == '.') {
      if (text.find('.') != std::string::npos) return false;
      if (text.empty() || text == "-") text.push_back('0');
      text.push_back('.');
      return true;
    }
    if (k == 'D') {
      if (text.empty() || text == "0") return false;
      text.pop_back();
      if (text.empty() || text == "-") text = "0";
      return true;
    }
    if (k == 'C') {
      if (text == "0") return false;
      text = "0";
      return true;
    }
    if (k == 'N') {
      if (text == "0") return false;
      if (!text.empty() && text[0] == '-')
        text.erase(0, 1);
      else
        text.insert(0, "-");
      return true;
    }
    return false;
  }
  void set(double v) {
    text = format(v);
    fresh = true;
  }

 private:
  int digits() const {
    return static_cast<int>(std::count_if(text.begin(), text.end(), [](char ch) { return ch >= '0' && ch <= '9'; }));
  }
};

}  // namespace units
