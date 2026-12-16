#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "GitaCore.h"
#include "UnitsCore.h"

static int checks = 0, failed = 0;
#define CHECK(c)                                                  \
  do {                                                            \
    checks++;                                                     \
    if (!(c)) {                                                   \
      failed++;                                                   \
      std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #c);    \
    }                                                             \
  } while (0)

static bool near(double a, double b) { return std::fabs(a - b) < 1e-6 * std::max(1.0, std::fabs(b)); }

int main() {
  using namespace units;
  const Category& len = kCategories[0];
  CHECK(near(convert(len, 0, 5, 1.0), 3.280839895));   // m -> ft
  CHECK(near(convert(len, 7, 1, 1.0), 1.609344));      // mi -> km
  const Category& temp = kCategories[2];
  CHECK(near(convert(temp, 0, 1, 100.0), 212.0));
  CHECK(near(convert(temp, 1, 0, 32.0), 0.0));
  CHECK(near(convert(temp, 0, 2, 0.0), 273.15));
  CHECK(near(convert(temp, 2, 1, 0.0), -459.67));
  CHECK(near(convert(kCategories[5], 2, 1, 1.0), 1024.0));  // MB -> KB, as the X4 shows
  CHECK(near(convert(kCategories[1], 0, 2, 1.0), 2.20462262));

  CHECK(format(3.280839895) == "3.28084");
  CHECK(format(1000.0) == "1000");
  CHECK(format(0.5) == "0.5");
  CHECK(format(-0.0) == "0");
  CHECK(format(1e-13) == "0");
  CHECK(format(NAN) == "-");

  // UNITS.TXT, as shipped on the X4 card, plus noise.
  auto c = parseCustom({"cm_to_in|0.3937008", "in_to_cm|2.54", "# comment", "", "bad", "x|notanumber",
                        " kg_to_lb | 2.20462 ", "tola|11.66\r"});
  CHECK(c.size() == 4);
  CHECK(c[0].from == "cm" && c[0].to == "in" && near(c[0].factor, 0.3937008));
  CHECK(c[2].from == "kg" && c[2].to == "lb");
  CHECK(c[3].from == "tola" && c[3].to.empty() && near(c[3].factor, 11.66));
  std::vector<std::string> many(20, "a_to_b|2");
  CHECK((int)parseCustom(many).size() == kMaxCustom);

  Entry e;
  CHECK(e.text == "1");
  CHECK(e.key('2') && e.text == "12");
  CHECK(e.key('.') && e.text == "12.");
  CHECK(!e.key('.'));
  CHECK(e.key('5') && near(e.value(), 12.5));
  CHECK(e.key('N') && e.text == "-12.5");
  CHECK(e.key('N') && e.text == "12.5");
  CHECK(e.key('D') && e.text == "12.");
  CHECK(e.key('C') && e.text == "0");
  CHECK(!e.key('C'));
  CHECK(!e.key('D'));
  CHECK(e.key('.') && e.text == "0.");
  CHECK(e.key('C'));
  CHECK(e.key('7') && e.text == "7");
  for (int i = 0; i < 20; i++) e.key('9');
  int digits = 0;
  for (char ch : e.text) digits += ch >= '0' && ch <= '9';
  CHECK(digits == 12);
  e.set(3.28084);
  CHECK(e.text == "3.28084");
  CHECK(e.key('4') && e.text == "4");  // typing after a conversion starts a new number
  e.set(2.5);
  CHECK(e.key('D') && e.text == "2.");  // but Del edits it
  Entry neg;
  neg.key('C');
  CHECK(!neg.key('N'));
  CHECK(neg.value() == 0.0);

  // Gita quotes, in the X4 file format.
  auto q = gita::parse({"# Daily Bhagvat Geeta Quote rows", "# Format: ordinal|reference|quote",
                        "1|Bhagavad Gita 2.47|Focus on your action, not on attachment to the result.",
                        "2|Bhagavad Gita 2.48|Remain steady | even here.", "", "3|Ref only|", "Gita 4.7|Two fields"});
  CHECK(q.size() == 3);
  CHECK(q[0].reference == "Bhagavad Gita 2.47");
  CHECK(q[0].text == "Focus on your action, not on attachment to the result.");
  CHECK(q[1].text == "Remain steady | even here.");
  CHECK(q[2].reference == "Gita 4.7" && q[2].text == "Two fields");
  CHECK(gita::pick(0, 18) == 0);
  CHECK(gita::pick(19, 18) == 1);  // the X4's day-of-year modulo count
  CHECK(gita::pick(364, 18) == 4);
  CHECK(gita::pick(5, 0) == 0);
  CHECK(!gita::builtin().empty());

  auto w = gita::wrap("aa bb cc dd", 5, [](const char* s) { return (int)std::string(s).size(); });
  CHECK(w.size() == 2 && w[0] == "aa bb" && w[1] == "cc dd");
  w = gita::wrap("averyverylongword x", 5, [](const char* s) { return (int)std::string(s).size(); });
  CHECK(w.size() == 2 && w[0] == "averyverylongword");
  CHECK(gita::wrap("   ", 5, [](const char*) { return 0; }).empty());

  std::printf("%d checks, %d failed\n", checks, failed);
  return failed ? 1 : 0;
}
