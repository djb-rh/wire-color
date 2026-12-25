#!/bin/sh
# Compile the screen drawing for the Mac and write one PNG per screen to out/.
set -e
here=$(cd "$(dirname "$0")" && pwd)
gfx="$here/../../.pio/libdeps/feather/Adafruit GFX Library@1.13.0"
[ -f "$gfx/Adafruit_GFX.cpp" ] || gfx="$here/../../.pio/libdeps/feather/Adafruit GFX Library"
mkdir -p "$here/out"
clang++ -std=c++17 -w -DARDUINO=10800 -I"$here/shim" -I"$gfx" \
    "$here/preview.cpp" "$gfx/Adafruit_GFX.cpp" -o "$here/out/preview"
"$here/out/preview" "$here/out"
for f in "$here"/out/*.bmp; do
    sips -s format png "$f" --out "${f%.bmp}.png" >/dev/null && rm "$f"
done
ls "$here/out"
