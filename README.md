# Vaachak for reTerminal Sticky (वाचक)

[![CI](https://github.com/vaachak-platform/vaachak-sticky/actions/workflows/ci.yml/badge.svg)](https://github.com/vaachak-platform/vaachak-sticky/actions/workflows/ci.yml)
[![Releases](https://img.shields.io/github/v/release/vaachak-platform/vaachak-sticky?label=Releases)](https://github.com/vaachak-platform/vaachak-sticky/releases)
[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)
[![Language: C++](https://img.shields.io/badge/C++-ESP32--S3-orange.svg)](docs/development/getting-started.md)
[![Hardware: reTerminal Sticky](https://img.shields.io/badge/Hardware-Seeed_reTerminal_Sticky-black.svg)](https://www.seeedstudio.com/reTerminal-Sticky-p-6861.html)
[![Target: E-Ink](https://img.shields.io/badge/Optimized_for-E--Ink-black.svg)](USER_GUIDE.md)

Vaachak for reTerminal Sticky is open firmware for the Seeed Studio reTerminal Sticky (ESP32-S3, 480 × 800 touch e-paper). It brings the Vaachak experience from [Vaachak OS](https://github.com/vaachak-platform/vaachak-os) on the Xteink X4 to the Sticky: the same Home, Library, Get books, Today, tools and games, and the same `/VAACHAK` SD-card files.

It is part of the [Vaachak platform](https://github.com/vaachak-platform), alongside [Vaachak OS](https://github.com/vaachak-platform/vaachak-os) for the Xteink X4, [Leisure Vaachak](https://github.com/vaachak-platform/vaachak-mobile) for Android, [Vaachak Study](https://github.com/vaachak-platform/vaachak-study) and [Vaachak for Supernote](https://github.com/vaachak-platform/vaachak-supernote).

The reader is built on [CrossInk](https://github.com/uxjulia/CrossInk), a fork of [CrossPoint Reader](https://github.com/crosspoint-reader/crosspoint-reader). See [Credits](CREDITS.md).

**Latest release:** [Vaachak for reTerminal Sticky 1.0.0](https://github.com/vaachak-platform/vaachak-sticky/releases/tag/v1.0.0). See the [release notes](docs/releases/v1.0.0.md) and the [changelog](CHANGELOG.md).

**Documentation:** [user guide](USER_GUIDE.md) · [screenshots](docs/screenshots.md) · [installation](docs/installation.md) · [development](docs/development/getting-started.md) · [scope](SCOPE.md) · [changelog](CHANGELOG.md) · [credits](CREDITS.md)

## What's in 1.0.0

![Vaachak home on the reTerminal Sticky](docs/images/screenshots/home.png)

| From Home | What you can do |
| --- | --- |
| **Continue reading** | Pick up the last book with its progress, or the one before it from the "Also reading" strip. |
| **Library** | Recent, Books, Files and Saved tabs. Books lists the newest added or downloaded first. Bookshelf with covers, search and sort, and reading stats. |
| **Get books** | Browse, search and download from Project Gutenberg, Standard Ebooks and your own OPDS catalogs. Books already on the card show "On device"; a finished download opens in the Library. Wi-Fi transfer from a computer. |
| **Productivity** | Today (date, tithi, mantra, events), a Calendar month view, Panchang and the Daily Mantra. |
| **Tools** | Unit Converter with your own rows, and the Daily Gita Quote. |
| **Games** | Sudoku (saved between sessions), Minesweeper and Memory Cards. |
| **Settings** | Wi-Fi, time and time zone, display, reader and device settings. |

The reader opens EPUB, TXT and XTC books, with bookmarks, reading themes (Compact, Default, Relaxed, Spacious), Bionic Reading, scalable fonts from 8 to 22 pt, a dictionary and reading statistics. Books in Indian languages can be prepared as XTC files at [vaachak.org](https://vaachak.org/).

The sleep screen shows a random image from `/VAACHAK/SLEEP`, as on Vaachak OS.

## SD-card layout

Vaachak for reTerminal Sticky reads the same files as Vaachak OS, so one card works on both devices.

```text
/books/                          EPUB, TXT and XTC books (any folder works)
/VAACHAK/SLEEP/                  800 × 480 BMP sleep images, one picked at random
/VAACHAK/APPS/PANCHANG/DATA/     Panchang year files, such as Y2026.TXT
/VAACHAK/APPS/CALENDAR/          *.TXT event files for Today and the Calendar
/VAACHAK/APPS/MANTRA/MANTRAS.TXT Your own daily mantras (optional)
/VAACHAK/APPS/BGQUOTE/QUOTES.TXT Gita quotes
/VAACHAK/APPS/UNITS/UNITS.TXT    Extra Unit Converter rows (optional)
/dictionaries/                   StarDict dictionaries
```

The [user guide](USER_GUIDE.md#sd-card-files) describes each file's format.

## Install

1. Download `firmware-sticky-v1.0.0.bin` from the [1.0.0 release](https://github.com/vaachak-platform/vaachak-sticky/releases/tag/v1.0.0).
2. Copy it to the SD card, then on the Sticky open **Settings › System › SD Card Firmware Update** and choose the file. Or flash it over USB as described in [Installation](docs/installation.md).
3. Later versions install from **Settings › System › Check for Updates** over Wi-Fi.

## Build

PlatformIO builds the firmware. Initialize the submodules once, then build and flash the Sticky environment:

```sh
git submodule update --init --recursive
pio run -e sticky                    # build
pio run -e sticky --target upload    # build and flash over USB
pio run -e sticky-simulator          # desktop simulator
```

Run `python3 scripts/capture_screenshots.py` after a simulator build to regenerate the [screenshots](docs/screenshots.md). See [Getting started](docs/development/getting-started.md) for prerequisites and [Testing and debugging](docs/development/testing-debugging.md) for unit tests, the simulator and static analysis.

## Source layout

Vaachak screens live in `src/vaachak/` (Home, Library, Today, tools and games). The reader, settings, Get books and the rest of the app come from CrossInk in `src/activities/`. Shared libraries are in `lib/`, and the device SDK is the `freeink-sdk/` submodule.

## Credits

Vaachak for reTerminal Sticky stands on the work of [CrossInk](https://github.com/uxjulia/CrossInk) by uxjulia, [CrossPoint Reader](https://github.com/crosspoint-reader/crosspoint-reader) and its contributors, the [FreeInk SDK](https://github.com/ma-r-s/freeink-sdk), and [HelloStickyOS](https://github.com/aimindseye/hellostickyos), its earlier Sticky base. The full list is in [Credits](CREDITS.md).

## License

[MIT](LICENSE). The license keeps the CrossPoint Reader copyright notices. Fonts, icons, libraries and other components keep their own terms; see [Credits](CREDITS.md) and the [FreeInk SDK notices](freeink-sdk/NOTICE).
