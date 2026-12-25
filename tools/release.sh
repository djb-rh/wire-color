#!/bin/sh
# Builds the release files into dist/ and the web installer into site/:
#   wire-color-<ver>.uf2      drag onto the FTHRS3BOOT drive (double-tap Reset)
#   wire-color-<ver>-app.bin  the app alone, for the web installer or
#                             esptool at offset 0x10000
# Neither touches the calibration, the Feather's own bootloader or its UF2
# boot drive. The version comes from WIRECOLOR_VERSION in platformio.ini.
# Usage: tools/release.sh            (then tools/publish_site.sh to push Pages)
set -e
cd "$(dirname "$0")/.."
ver=$(sed -n 's/.*WIRECOLOR_VERSION=\\"\([^\\]*\)\\".*/\1/p' platformio.ini)
[ -n "$ver" ] || { echo "no WIRECOLOR_VERSION in platformio.ini" >&2; exit 1; }
~/.platformio/penv/bin/pio run -e feather
rm -rf dist site && mkdir -p dist site
cp .pio/build/feather/firmware.bin "dist/wire-color-$ver-app.bin"
~/.platformio/penv/bin/python tools/make_uf2.py .pio/build/feather/firmware.bin "dist/wire-color-$ver.uf2"
cp "dist/wire-color-$ver-app.bin" site/
cp ~/.platformio/packages/framework-arduinoespressif32/tools/partitions/boot_app0.bin site/
sed -e "s/@VER@/$ver/g" web-installer/index.html > site/index.html
sed -e "s/@VER@/$ver/g" web-installer/manifest.json > site/manifest.json
cp docs/img/screen-ready.png docs/img/screen-network-orange.png docs/img/wire-color-reader-photo.jpg site/
touch site/.nojekyll
ls -la dist site
