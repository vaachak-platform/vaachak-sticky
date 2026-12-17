#pragma once
// Finds a day's Panchang entry on the SD card without loading the whole file:
// the year's Y<year>.TXT first, then any other .TXT in the Panchang folder
// (a file covering several years, like PANCHANG_2026_2027.TXT, works too).

#include "TodayCore.h"

namespace vaachak {

bool findPanchang(const today::Date& day, today::Panchang& out);

}  // namespace vaachak
