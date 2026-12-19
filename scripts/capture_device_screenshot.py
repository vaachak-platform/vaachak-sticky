#!/usr/bin/env python3
"""Save screenshots from a real reTerminal Sticky over its USB serial port.

The firmware answers the `CMD:SCREENSHOT` line (src/network/UsbSerialFileTransfer.cpp,
src/main.cpp) by streaming its 1-bit framebuffer: a `SCREENSHOT_START:<bytes>`
line, the raw bytes, then `SCREENSHOT_END`. This script sends the command,
rotates the 800 x 480 panel buffer upright (480 x 800, the same rotation as the
on-device Power + Down screenshot) and writes a PNG.

The firmware has no remote key input, so you move around the Sticky yourself;
the script captures whenever you press Enter.

    pip install pyserial pillow

    # one capture of whatever is on screen
    python3 scripts/capture_device_screenshot.py home

    # several: navigate on the device, press Enter here for each
    python3 scripts/capture_device_screenshot.py home library today --out docs/images/screenshots

Use --port if the Sticky is not found automatically (for example COM3 on Windows).
Run it with the serial monitor closed; only one program can hold the port.
"""

from __future__ import annotations

import argparse
import glob
import os
import sys
import time
from pathlib import Path

try:
    import serial  # pyserial
except ImportError:  # pragma: no cover
    sys.exit("pyserial is missing: pip install pyserial")

ROOT = Path(__file__).resolve().parents[1]
PANEL_W, PANEL_H = 800, 480  # native framebuffer; the upright screen is 480 x 800
START = b"SCREENSHOT_START:"
END = b"SCREENSHOT_END"


def find_port() -> str:
    for pattern in ("/dev/cu.usbmodem*", "/dev/tty.usbmodem*", "/dev/ttyACM*"):
        hits = sorted(glob.glob(pattern))
        if hits:
            return hits[0]
    sys.exit("No Sticky found on USB. Plug it in or pass --port (COM3 on Windows).")


def open_port(port: str) -> serial.Serial:
    ser = serial.Serial()
    ser.port, ser.baudrate, ser.timeout = port, 115200, 0.5
    # Leave DTR/RTS released so opening the port does not reset the board.
    ser.dtr = False
    ser.rts = False
    ser.open()
    time.sleep(0.2)
    ser.reset_input_buffer()
    return ser


def read_until(ser: serial.Serial, marker: bytes, timeout: float) -> bytes:
    """Read bytes until `marker` appears; return everything after it on that line."""
    deadline, buf = time.time() + timeout, bytearray()
    while time.time() < deadline:
        buf += ser.read(max(1, ser.in_waiting))
        at = buf.find(marker)
        if at >= 0:
            newline = buf.find(b"\n", at)
            if newline >= 0:
                return bytes(buf[at + len(marker):newline]) + b"\0" + bytes(buf[newline + 1:])
    raise TimeoutError(f"No {marker.decode()} reply. Is this Vaachak sticky firmware, and is the monitor closed?")


def grab(ser: serial.Serial, timeout: float = 15.0) -> bytes:
    ser.reset_input_buffer()
    ser.write(b"CMD:SCREENSHOT\n")
    ser.flush()
    head = read_until(ser, START, 10.0)
    size_text, _, rest = head.partition(b"\0")
    size = int(size_text)
    if size != PANEL_W * PANEL_H // 8:
        raise RuntimeError(f"Unexpected framebuffer size {size}; expected {PANEL_W * PANEL_H // 8}")
    data = bytearray(rest)
    deadline = time.time() + timeout
    while len(data) < size and time.time() < deadline:
        data += ser.read(size - len(data))
    if len(data) < size:
        raise TimeoutError(f"Screenshot stopped after {len(data)} of {size} bytes")
    return bytes(data[:size])


def save_png(raw: bytes, path: Path) -> None:
    from PIL import Image
    image = Image.frombytes("1", (PANEL_W, PANEL_H), raw)
    # Same mapping as ScreenshotUtil::saveFramebufferAsBmp: out(x, y) = src(y, H - 1 - x).
    image = image.transpose(Image.Transpose.ROTATE_270).convert("L")
    path.parent.mkdir(parents=True, exist_ok=True)
    image.save(path, optimize=True)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("names", nargs="+", help="output names, one per capture (no extension)")
    parser.add_argument("--port")
    parser.add_argument("--out", type=Path, default=ROOT / "docs" / "images" / "screenshots")
    parser.add_argument("--settle", type=float, default=1.5, help="seconds to wait after Enter for the e-paper refresh")
    parser.add_argument("--no-prompt", action="store_true", help="capture every name back to back (same screen)")
    args = parser.parse_args()

    ser = open_port(args.port or find_port())
    try:
        for name in args.names:
            if not args.no_prompt:
                input(f"[{name}] Show the screen on the Sticky, then press Enter... ")
            time.sleep(args.settle)
            path = args.out / f"{name}.png"
            save_png(grab(ser), path)
            print(f"saved {path}")
    finally:
        ser.close()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
