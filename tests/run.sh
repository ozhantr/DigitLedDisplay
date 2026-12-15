#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
build=$(mktemp -d)
trap 'rm -rf "$build"' EXIT
"${CXX:-c++}" -std=c++17 -DARDUINO=10819 -Itests/stubs -Isrc \
    tests/display.cpp src/DigitLedDisplay.cpp -o "$build/display"
"$build/display"
