# Vaachak for reTerminal Sticky scope

Vaachak for reTerminal Sticky is reader-first firmware for the Seeed reTerminal Sticky. It brings the Vaachak OS experience to the Sticky on top of the CrossInk reader. Reading comes first; everything else is small, offline-friendly and shares the `/VAACHAK` SD-card files with Vaachak OS.

## In scope

- **Reading:** EPUB, TXT and XTC books, typography, bookmarks, reading themes, Bionic Reading, dictionary lookup and reading statistics, as provided by CrossInk.
- **Library:** Recent, Books, Files and Saved tabs, the Bookshelf and finished-book tracking.
- **Get books:** free OPDS catalogs (Project Gutenberg, Standard Ebooks and catalogs the user adds) and Wi-Fi transfer.
- **Vaachak Home and design:** the Continue reading card, category tiles and the Vaachak screen chrome, matching Vaachak OS.
- **Today:** date, Panchang, mantra and calendar events read from `/VAACHAK/APPS` files.
- **Small tools and games:** the Unit Converter, Daily Gita Quote, Sudoku, Minesweeper and Memory Cards. New ones should match an existing Vaachak OS app and stay offline.
- **Sleep images** from `/VAACHAK/SLEEP`.
- **Sticky hardware:** display, touch, tilt, battery, clock, SD card and Wi-Fi on the reTerminal Sticky.
- **Releases:** one `firmware-sticky-v<version>.bin` per GitHub release, installed from the SD card or with Check for Updates.

## Out of scope

- **Other devices.** The Xteink X3, X4, X4 Classic, X4 Pro, BOOX Picco and EEGO A4 builds were removed in 1.0.0. Use [CrossInk](https://github.com/uxjulia/CrossInk) or [Vaachak OS](https://github.com/vaachak-platform/vaachak-os) for those.
- **Active connectivity:** web browsers, RSS or news feeds, social feeds and background syncing that drains the battery.
- **Media playback:** audio players and audiobooks.
- **Complex annotation:** typed notes and handwriting.
- **PDF rendering:** fixed-layout pages read poorly on a small e-ink screen.

## Evaluating an idea

Ask whether it improves reading, or matches something Vaachak OS already does, without taking memory, battery or attention away from reading. Prefer a change to an existing screen or SD file over a new screen, setting or dependency.

## Upstream

Reader and engine changes that would help every CrossInk device belong upstream in [CrossInk](https://github.com/uxjulia/CrossInk) or [CrossPoint Reader](https://github.com/crosspoint-reader/crosspoint-reader) first. This repository merges them when it updates.
