#!/bin/sh
# Build the desktop preview and render docs/screen.png and docs/icons.png.
# Needs a C++ compiler and Python 3 with Pillow (pip install pillow).
set -e
cd "$(dirname "$0")"
OUT=out
mkdir -p "$OUT"
c++ -std=c++17 -O1 -Wall -Wno-unused-function -I mock -o "$OUT/preview" preview.cpp ../../src/wepdl/wepdl.cpp
"$OUT/preview" screen > "$OUT/screen.bin"
"$OUT/preview" icons  > "$OUT/icons.bin"
PY=${PYTHON:-python3}
$PY render.py "$OUT/screen.bin" ../../docs/screen.png
$PY render.py "$OUT/icons.bin"  ../../docs/icons.png
