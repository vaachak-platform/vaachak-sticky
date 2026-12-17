---
title: Installation
nav_order: 2
---

# Installation

Vaachak for reTerminal Sticky runs on the [Seeed Studio reTerminal Sticky](https://www.seeedstudio.com/reTerminal-Sticky-p-6861.html). Each release on the [releases page](https://github.com/vaachak-platform/vaachak-sticky/releases) has a `firmware-sticky-v<version>.bin` file.

## Update from the SD card

Use this when the Sticky already runs Vaachak, CrossInk or HelloStickyOS.

1. Download `firmware-sticky-v<version>.bin` from the [latest release](https://github.com/vaachak-platform/vaachak-sticky/releases/latest).
2. Copy it to the SD card. Any folder works.
3. On the Sticky, open **Settings › System › SD Card Firmware Update**, choose the file and confirm.
4. Keep the Sticky on until it restarts.

## Update over Wi-Fi

Once Vaachak is installed, **Settings › System › Check for Updates** finds the latest Vaachak release and installs it.

## Flash over USB

Use this for a first install, or if the Sticky does not start.

### From a release file

You need [esptool](https://docs.espressif.com/projects/esptool/en/latest/esp32s3/) (`pip install esptool`). Connect the Sticky with a USB-C cable and find its serial port, for example `/dev/ttyACM0` on Linux, `/dev/cu.usbmodem…` on macOS or `COM3` on Windows.

```sh
esptool --chip esp32s3 --port /dev/ttyACM0 erase-region 0xe000 0x2000
esptool --chip esp32s3 --port /dev/ttyACM0 write-flash 0x10000 firmware-sticky-v1.0.0.bin
```

The first command clears the record of which firmware slot to start, so the Sticky starts the image written by the second. Your SD card is not touched.

### From source

With [PlatformIO](https://platformio.org/) and this repository checked out with its submodules:

```sh
pio run -e sticky --target upload
```

This writes the bootloader, partition table and firmware. See [Getting started](development/getting-started.md).

## First start

1. Insert the SD card. Vaachak creates its settings under `/.crosspoint` on first start.
2. Open **Settings › System › Device › Clock UTC Offset** and set your time zone.
3. Copy books and the `/VAACHAK` folder from your Vaachak OS card, or see the [user guide](../USER_GUIDE.md#sd-card-files) for each file.

## Languages and hyphenation

English and English hyphenation are built in. See [Languages](./languages.md) for other menu languages.
