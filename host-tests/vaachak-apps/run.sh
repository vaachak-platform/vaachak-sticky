#!/bin/sh
# Builds and runs the Unit Converter and Gita quote tests. No device and no
# PlatformIO: UnitsCore.h and GitaCore.h are freestanding C++17.
#
#   host-tests/vaachak-apps/run.sh
set -e
cd "$(dirname "$0")"
BUILD_DIR="${TMPDIR:-/tmp}/$(basename "${CXX:-c++}")-vaachak-apps-tests-$(cd ../.. && pwd | cksum | cut -d" " -f1)"
mkdir -p "$BUILD_DIR"
"${CXX:-c++}" -std=c++17 -Wall -Wextra -Werror -O2 -I../../src/apps_local/vaachakapps test.cpp -o "$BUILD_DIR/test"
"$BUILD_DIR/test"
