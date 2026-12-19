#!/usr/bin/env python3
"""Capture the Vaachak for reTerminal Sticky documentation screenshots.

Runs the `sticky-simulator` build headless (SDL dummy video driver), drives it
with a scripted key tour (CROSSPOINT_SIM_INPUT_SCRIPT), and saves the screen at
chosen moments (CROSSPOINT_SIM_SCREENSHOTS). BMP captures are converted to PNG
in the output folder (default docs/images/screenshots).

Everything runs against a throw-away SD card (`fs_`) seeded with deterministic
sample data, so the same command gives the same pictures on any machine.

    pio run -e sticky-simulator
    python3 scripts/capture_screenshots.py            # tour + reader
    python3 scripts/capture_screenshots.py --list     # show shot names
    python3 scripts/capture_screenshots.py --only home,today

Requires Pillow (`pip install pillow`) and the simulator binary. See
docs/screenshots.md.
"""

from __future__ import annotations

import argparse
import datetime
import json
import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
DEFAULT_OUT = ROOT / "docs" / "images" / "screenshots"
BOOK = ROOT / "test" / "epubs" / "test_reader_rendering_matrix.epub"

KEY_GAP_MS = 700       # time between key presses; e-paper refresh is simulated but slower screens need room
SETTLE_MS = 1000       # wait after the last key before the capture
START_MS = 2500        # boot and first render

# Home selection: 0 is the Continue card, 1..6 are the tiles in a 2-column grid
# (mirrors vaachak::home::moveSelection in src/vaachak/home/HomeView.cpp).
HOME_TILES = {"library": 1, "getbooks": 2, "productivity": 3, "tools": 4, "games": 5, "settings": 6}

# Tour: ("shot", name) captures the screen; ("open", tile) selects a Home tile
# and opens it; ("row", n) opens row n of the current category screen (0-based;
# touch boards start with no row selected, so the first press selects row 0);
# ("back",) goes back one screen.
TOUR = [
    ("shot", "home"),
    ("open", "library"), ("shot", "library"),
    ("row", 0), ("shot", "library-books"), ("back",), ("back",),
    ("open", "getbooks"), ("shot", "get-books"), ("back",),
    ("open", "productivity"), ("shot", "productivity"),
    ("row", 0), ("shot", "calendar"), ("back",),
    ("row", 1), ("shot", "panchang"), ("back",),
    ("row", 2), ("shot", "mantra"), ("back",),
    ("row", 3), ("shot", "today"), ("back",), ("back",),
    ("open", "tools"), ("shot", "tools"),
    ("row", 0), ("shot", "unit-converter"), ("back",),
    ("row", 1), ("shot", "gita-quote"), ("back",), ("back",),
    ("open", "games"), ("shot", "games"),
    ("row", 0), ("shot", "sudoku"), ("back",),
    ("row", 1), ("shot", "minesweeper"), ("back",),
    ("row", 2), ("shot", "memory-cards"), ("back",), ("back",),
    ("open", "settings"), ("shot", "settings"),
]
TOUR_SHOTS = [s[1] for s in TOUR if s[0] == "shot"]
ALL_SHOTS = TOUR_SHOTS + ["reader"]


def move_home(sel: int, key: str) -> int:
    """Port of vaachak::home::moveSelection for 7 selectable items."""
    n = 7
    if key == "LEFT":
        return (sel + n - 1) % n
    if key == "RIGHT":
        return (sel + 1) % n
    if key == "UP":
        return n - 2 if sel == 0 else (0 if sel <= 2 else sel - 2)
    if key == "DOWN":
        return 1 if sel == 0 else (sel + 2 if sel + 2 < n else 0)
    return sel


def home_keys(src: int, dst: int) -> list[str]:
    """Shortest key path between two Home selections (breadth-first)."""
    frontier, seen = [(src, [])], {src}
    while frontier:
        sel, path = frontier.pop(0)
        if sel == dst:
            return path
        for key in ("RIGHT", "DOWN", "LEFT", "UP"):
            nxt = move_home(sel, key)
            if nxt not in seen:
                seen.add(nxt)
                frontier.append((nxt, path + [key]))
    raise ValueError("unreachable Home selection")


def build_script(names: set[str], out: Path) -> tuple[str, str]:
    """Return (input script, screenshot schedule) for the selected shots."""
    events: list[tuple[int, str]] = []
    shots: list[tuple[int, str]] = []
    t = START_MS
    home_sel = 0          # Home keeps its selection when a tile is closed
    row_sel = -1          # current category's selected row (-1 = none yet)
    depth = 0             # 0 Home, 1 category, 2 child

    def press(key: str) -> None:
        nonlocal t
        events.append((t, key))
        t += KEY_GAP_MS

    for step in TOUR:
        kind = step[0]
        if kind == "open":
            for key in home_keys(home_sel, HOME_TILES[step[1]]):
                home_sel = move_home(home_sel, key)
                press(key)
            press("ENTER")
            depth, row_sel = 1, -1
        elif kind == "row":
            while row_sel < step[1]:
                row_sel += 1
                press("DOWN")
            press("ENTER")
            depth = 2
        elif kind == "back":
            press("BACK")
            depth -= 1
            if depth == 1:
                pass  # the category keeps its row selection
        elif kind == "shot":
            if step[1] in names:
                shots.append((t - KEY_GAP_MS + SETTLE_MS if events else START_MS, step[1]))
            # keep time moving so the capture happens before the next key
            t = max(t, (shots[-1][0] + KEY_GAP_MS) if shots and shots[-1][1] == step[1] else t)
    events.append((t + 500, "QUIT"))
    script = ";".join(f"{ms}:{key}" for ms, key in events)
    schedule = ";".join(f"{ms}:{out / (name + '.bmp')}" for ms, name in shots)
    return script, schedule


def seed_sd(sd: Path, year: int, today: datetime.date) -> None:
    """Fill a throw-away SD card with the deterministic Vaachak sample data."""
    state = sd / ".crosspoint"
    state.mkdir(parents=True)
    (state / "state.json").write_text(json.dumps({"showBootScreen": False}))
    (sd / "books").mkdir()
    shutil.copy2(BOOK, sd / "books" / BOOK.name)

    apps = sd / "VAACHAK" / "APPS"
    for sub in ("PANCHANG/DATA", "CALENDAR", "MANTRA", "BGQUOTE", "UNITS"):
        (apps / sub).mkdir(parents=True)

    tithis = ["Shukla Prathama", "Shukla Dwitiya", "Shukla Tritiya", "Shukla Chaturthi", "Shukla Panchami",
              "Shukla Shashthi", "Shukla Saptami", "Shukla Ashtami", "Shukla Navami", "Shukla Dashami"]
    nakshatras = ["Ashwini", "Bharani", "Krittika", "Rohini", "Mrigashira", "Ardra", "Punarvasu"]
    lines, day = ["# Sample Panchang for documentation screenshots"], datetime.date(year, 1, 1)
    while day.year == year:
        n = day.timetuple().tm_yday
        lines.append(f"{day.isoformat()}|{tithis[n % len(tithis)]}|{nakshatras[n % len(nakshatras)]}|")
        day += datetime.timedelta(days=1)
    (apps / "PANCHANG/DATA" / f"Y{year}.TXT").write_text("\n".join(lines) + "\n")

    def when(delta: int) -> str:
        return (today + datetime.timedelta(days=delta)).isoformat()

    (apps / "CALENDAR" / "EVENTS.TXT").write_text(
        f"{when(0)}|Reading|Book club|Chapter 4 discussion\n"
        f"{when(1)}|Holiday|Sample holiday|\n"
        f"{when(3)}|Reminder|Library return|\n"
        f"{when(8)}|Reading|Finish the novel|\n")
    (apps / "MANTRA" / "MANTRAS.TXT").write_text(
        "\n".join(f"{d}|Om Namah Shivaya|Salutations to Shiva" for d in
                  ("Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday", "Sunday")) + "\n")
    (apps / "BGQUOTE" / "QUOTES.TXT").write_text(
        "1|2.47|You have a right to your actions, but never to the fruits of your actions.\n"
        "2|6.5|Lift yourself by your own efforts; do not let yourself sink.\n")
    (apps / "UNITS" / "UNITS.TXT").write_text("cm_to_in|0.3937008\nkm_to_mi|0.6213712\n")


def run_sim(program: Path, sd: Path, script: str, schedule: str, extra_env: dict[str, str] | None = None,
            timeout: int = 240) -> subprocess.CompletedProcess:
    env = {k: v for k, v in os.environ.items() if not k.startswith(("CROSSPOINT_SIM_", "CROSSINK_SIMULATOR_SMOKE"))}
    env.update(SDL_VIDEODRIVER="dummy", CROSSPOINT_SIM_INPUT_SCRIPT=script,
               CROSSPOINT_SIM_SCREENSHOTS=schedule, CROSSINK_TEST_SD=str(sd / "fs_"))
    env.update(extra_env or {})
    return subprocess.run([str(program)], cwd=sd, env=env, capture_output=True, text=True, timeout=timeout)


def to_png(bmp: Path, dest: Path) -> None:
    from PIL import Image
    Image.open(bmp).convert("L").save(dest, optimize=True)
    bmp.unlink()


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--env", default="sticky-simulator")
    parser.add_argument("--program", type=Path, help="simulator binary (default .pio/build/<env>/program)")
    parser.add_argument("--output", type=Path, default=DEFAULT_OUT)
    parser.add_argument("--only", help="comma-separated shot names")
    parser.add_argument("--list", action="store_true", help="print the shot names and exit")
    parser.add_argument("--keep-bmp", action="store_true", help="keep the raw BMP captures")
    args = parser.parse_args()

    if args.list:
        print("\n".join(ALL_SHOTS))
        return 0
    names = set(args.only.split(",")) if args.only else set(ALL_SHOTS)
    unknown = names - set(ALL_SHOTS)
    if unknown:
        print(f"Unknown shots: {', '.join(sorted(unknown))}. Use --list.", file=sys.stderr)
        return 2
    program = args.program or ROOT / ".pio" / "build" / args.env / "program"
    if not program.exists():
        print(f"Simulator binary not found: {program}\nRun: pio run -e {args.env}", file=sys.stderr)
        return 2
    args.output.mkdir(parents=True, exist_ok=True)
    today = datetime.date.today()
    failures = 0

    with tempfile.TemporaryDirectory(prefix="vaachak-shots-") as tmp:
        # 1. Home -> category -> screen tour on an SD card with no book open.
        tour_names = names & set(TOUR_SHOTS)
        if tour_names:
            sd = Path(tmp) / "tour"
            seed_sd(sd / "fs_", today.year, today)
            script, schedule = build_script(tour_names, args.output)
            result = run_sim(program, sd, script, schedule)
            if result.returncode:
                print(result.stdout[-2000:] + result.stderr[-2000:], file=sys.stderr)
                failures += 1

        # 2. Reader: resume straight into the book, as after a power-wake.
        if "reader" in names:
            sd = Path(tmp) / "reader"
            seed_sd(sd / "fs_", today.year, today)
            (sd / "fs_/.crosspoint/state.json").write_text(json.dumps({
                "openEpubPath": f"/books/{BOOK.name}", "lastSleepFromReader": True, "showBootScreen": False}))
            result = run_sim(program, sd, "6000:QUIT", f"4500:{args.output / 'reader.bmp'}",
                             {"CROSSPOINT_SIM_WAKE_REASON": "power"})
            if result.returncode:
                print(result.stdout[-2000:] + result.stderr[-2000:], file=sys.stderr)
                failures += 1

    for name in sorted(names):
        bmp, png = args.output / f"{name}.bmp", args.output / f"{name}.png"
        if bmp.exists():
            if args.keep_bmp:
                print(f"captured {bmp}")
            else:
                to_png(bmp, png)
                print(f"captured {png}")
        else:
            print(f"MISSING {name}: no capture was written", file=sys.stderr)
            failures += 1
    return 1 if failures else 0


if __name__ == "__main__":
    raise SystemExit(main())
