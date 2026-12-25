"""Wrap an ESP32-S3 app image as a UF2 file for the Feather's boot drive.

    python tools/make_uf2.py firmware.bin out.uf2
"""
import sys

from flash_uf2 import FAMILY_ESP32S3, make_uf2

with open(sys.argv[1], "rb") as f:
    data = make_uf2(f.read(), FAMILY_ESP32S3)
with open(sys.argv[2], "wb") as f:
    f.write(data)
print("wrote %s (%d bytes)" % (sys.argv[2], len(data)))
