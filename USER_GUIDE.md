# Vaachak for reTerminal Sticky user guide

This guide covers the Vaachak screens on the Seeed reTerminal Sticky. The reader, settings and transfer screens come from CrossInk; their detailed guides are linked at the end.

## Getting around

- Tap a tile, row or button to open it. Swipe up or down to move through long lists.
- Tap **<** at the top left, or swipe right from the left edge, to go back.
- In a book, tap or swipe to turn pages. Tap the middle of the page for the reader menu. The Sticky's tilt sensor can also turn pages; see [Controls](docs/controls.md).
- A short press of the power button sleeps; press it again to wake.

## Home

Home shows the date and today's tithi at the top, then:

- **Continue reading**: the last book you opened, with its chapter and progress. Tap it to keep reading.
- **Also reading**: the book you opened before that.
- Six tiles: **Library**, **Get books**, **Productivity**, **Tools**, **Games** and **Settings**.

![Vaachak home](docs/images/screenshots/home.png)

## Library

- **Continue reading** opens the last book.
- **Books and files** opens the Library tabs:
  - **Recent**: the books you opened, the latest first, with progress.
  - **Books**: every book on the card, the newest added or downloaded first.
  - **Files**: the card's folders.
  - **Saved**: books with bookmarks.
- **Bookmarks** lists the places you saved in books.
- **Bookshelf** shows covers, with sorting and search.
- **Reading stats** shows time and pages read.

![Library](docs/images/screenshots/library.png)

## Get books

- **Online catalogs**: Project Gutenberg and Standard Ebooks are set up on first boot. Browse, search and tap a book to download it. When the download finishes, the Library opens with the new book selected.
- Books already on the card show **On device**. Tapping one opens it in the Library instead of downloading a second copy.
- **My catalogs**: add any OPDS catalog, such as Calibre or COPS, with an optional sign-in.
- **Wi-Fi transfer**: copy books and files from a computer's browser. See [Web server](docs/webserver.md).

For books in Indian languages, prepare an XTC file at [vaachak.org](https://vaachak.org/) and copy it to the card.

![Get books](docs/images/screenshots/get-books.png)

## Productivity

- **Today**: the date, the day's mantra, the Panchang entry and the next calendar events.
- **Calendar**: a month view. Days with events are marked; tap a day to see them.
- **Panchang**: today's tithi, nakshatra and note.
- **Daily Mantra**: the weekday's mantra and its meaning.

![Productivity](docs/images/screenshots/productivity.png)

## Tools

- **Unit Converter**: length, weight, temperature and more, plus your own rows from `UNITS.TXT`.
- **Daily Gita Quote**: one verse a day from `QUOTES.TXT`.

![Tools](docs/images/screenshots/tools.png)

## Games

- **Sudoku**: your game is saved between sessions.
- **Minesweeper** and **Memory Cards**.

![Games](docs/images/screenshots/games.png)

## Taking a screenshot

Press **Power + Down** together. The Sticky saves a `.bmp` in the `screenshots` folder on the SD card. To capture over USB instead, or to regenerate every picture in this guide, see [Screenshots](docs/screenshots.md).

## Settings

Wi-Fi, display, reader, controls and system settings. Two you will want early:

- **Settings › System › Device › Clock UTC Offset**: set your time zone so the date and Panchang day are right. The offset is fixed, so change it by hand when daylight saving starts or ends.
- **Settings › System › Check for Updates**: installs new Vaachak releases over Wi-Fi.

## Sleep screen

With the sleep screen set to Dark or Light (the default), the Sticky shows a random image from `/VAACHAK/SLEEP` when it sleeps. Use 800 × 480 BMP images, the same files Vaachak OS uses; they are drawn sideways to fill the upright screen. With no images in the folder, the plain Vaachak sleep screen shows instead. Other sleep screens, such as the book cover or reading stats, are under **Settings › Display › Sleep Screen**.

## SD-card files

All files are plain text in UTF-8, one entry per line. Lines starting with `#` are comments. These are the same files Vaachak OS reads on the X4.

| File | Line format | Example |
| --- | --- | --- |
| `/VAACHAK/APPS/PANCHANG/DATA/Y<year>.TXT` | `YYYY-MM-DD\|Tithi\|Nakshatra\|Note` | `2026-12-17\|Shukla Saptami\|Uttara Bhadrapada\|` |
| `/VAACHAK/APPS/CALENDAR/*.TXT` | `YYYY-MM-DD\|Category\|Title\|Detail` or `YYYY-MM-DD\|Title\|Detail` | `2026-12-25\|Holiday\|Christmas\|` |
| `/VAACHAK/APPS/MANTRA/MANTRAS.TXT` | `Weekday\|Mantra\|Meaning` | `Monday\|Om Namah Shivaya\|Salutations to Shiva` |
| `/VAACHAK/APPS/BGQUOTE/QUOTES.TXT` | `Number\|Reference\|Quote` | `1\|2.47\|You have a right to your actions...` |
| `/VAACHAK/APPS/UNITS/UNITS.TXT` | `from_to_to\|factor` | `cm_to_in\|0.3937008` |
| `/VAACHAK/SLEEP/*.BMP` | 800 × 480 BMP images | `SLEEP01.BMP` |

Without `MANTRAS.TXT`, the built-in mantra for each weekday is shown.

## More guides

- [Installation](docs/installation.md)
- [Reader features](docs/reader-features.md) and [controls](docs/controls.md)
- [Touch navigation](docs/touch-navigation.md)
- [Dictionary](docs/dictionary.md) and [SD-card fonts](docs/sd-card-fonts.md)
- [Web server and Wi-Fi transfer](docs/webserver.md)
- [Troubleshooting](docs/troubleshooting.md)
- [Screenshots](docs/screenshots.md)
