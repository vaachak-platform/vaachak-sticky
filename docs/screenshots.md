---
title: Screenshots
nav_order: 16
---

# Vaachak for reTerminal Sticky screenshots

Screenshots of the Vaachak screens on the Seeed reTerminal Sticky, for the README, the [user guide](../USER_GUIDE.md) and release pages. The images live in `docs/images/screenshots/`.

## Regenerate them

### From the simulator (automatic)

One command drives the desktop simulator through every screen and saves the pictures. It runs against a throw-away SD card seeded with sample Panchang, calendar, mantra, quote and unit files, so the output is the same on every machine.

```sh
pip install pillow
pio run -e sticky-simulator
python3 scripts/capture_screenshots.py
```

- `--list` prints the shot names; `--only home,today` captures just those.
- `--output DIR` changes the folder (default `docs/images/screenshots`); `--keep-bmp` keeps the raw BMPs.
- The script presses keys (`ENTER`, `BACK`, arrows) through `CROSSPOINT_SIM_INPUT_SCRIPT` and saves the screen at set times through `CROSSPOINT_SIM_SCREENSHOTS`, headless with `SDL_VIDEODRIVER=dummy`. If a shot shows the wrong screen after a UI change, adjust the `TOUR` list at the top of `scripts/capture_screenshots.py`.
- The simulator cannot draw book images, so covers on Home and the Bookshelf are blank. Take those from the device.

### From the device (USB)

`scripts/capture_device_screenshot.py` asks a real Sticky for its screen over the USB serial port (the firmware's `CMD:SCREENSHOT` command) and saves an upright 480 × 800 PNG. The firmware has no remote key input, so you move around the Sticky by hand and press Enter in the terminal for each capture.

```sh
pip install pyserial pillow
python3 scripts/capture_device_screenshot.py home library today
```

Close the serial monitor first (only one program can hold the port), and pass `--port` if the Sticky is not found (for example `--port COM3`). On the Sticky itself, **Power + Down** saves a `.bmp` to the `screenshots` folder on the SD card.

## Gallery

### Home

![Home](images/screenshots/home.png)

Date and tithi, the Continue reading card, and the six category tiles.

### Library

![Library](images/screenshots/library.png)

Continue reading, Books and files, Bookmarks, Bookshelf and Reading stats.

### Books and files

![Books and files](images/screenshots/library-books.png)

Recent, Books, Files and Saved tabs.

### Get books

![Get books](images/screenshots/get-books.png)

Online catalogs, Wi-Fi transfer and My catalogs.

### Productivity

![Productivity](images/screenshots/productivity.png)

Calendar, Panchang, Daily Mantra and Today.

### Calendar

![Calendar](images/screenshots/calendar.png)

Month view; days with events are marked.

### Panchang

![Panchang](images/screenshots/panchang.png)

Today's tithi and nakshatra.

### Daily Mantra

![Daily Mantra](images/screenshots/mantra.png)

The weekday's mantra and its meaning.

### Today

![Today](images/screenshots/today.png)

Date, mantra, Panchang entry and upcoming events.

### Tools

![Tools](images/screenshots/tools.png)

Unit Converter and Daily Gita Quote.

### Unit Converter

![Unit Converter](images/screenshots/unit-converter.png)

Built-in and `UNITS.TXT` conversions.

### Daily Gita Quote

![Daily Gita Quote](images/screenshots/gita-quote.png)

One verse a day from `QUOTES.TXT`.

### Games

![Games](images/screenshots/games.png)

Sudoku, Minesweeper and Memory Cards.

### Sudoku

![Sudoku](images/screenshots/sudoku.png)

Saved between sessions.

### Minesweeper

![Minesweeper](images/screenshots/minesweeper.png)

### Memory Cards

![Memory Cards](images/screenshots/memory-cards.png)

### Settings

![Settings](images/screenshots/settings.png)

Wi-Fi, display, reader, controls and system.

### Reader

![Reader](images/screenshots/reader.png)

An EPUB open in the reader.
