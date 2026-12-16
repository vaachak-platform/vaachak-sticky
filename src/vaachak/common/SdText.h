#pragma once
// Small SD helpers shared by the Vaachak apps: read a text file into lines and
// tell today's local date from the RTC and the user's UTC offset.

#include <string>
#include <vector>

namespace vaachak {

// Lines of a text file, read in chunks up to `cap` bytes; empty when it is missing.
std::vector<std::string> readLines(const char* path, size_t cap = 256 * 1024);

// Today's local date. False (and 2026-01-01) when the clock is not set.
bool localDate(int& year, int& month, int& day);

// Day of the year from 0 (1 January is 0).
int dayOfYear(int year, int month, int day);

// Read and write a small binary save under /.crosspoint/vaachak/.
bool loadBlob(const char* name, void* data, size_t size);
bool saveBlob(const char* name, const void* data, size_t size);

}  // namespace vaachak
