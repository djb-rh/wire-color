"""Save what is on the Feather's screen as a PNG (firmware 0.5.0 on).

    ~/.platformio/penv/bin/python tools/screenshot.py out.png [keys]

keys are serial commands sent first, e.g. t2 = show the network-mode answer
for orange, m = switch mode. The board must be awake and tools/log_serial.py
must not be running (one program per port).
"""
import struct
import sys
import time
import zlib

import serial
from serial.tools import list_ports


def port():
    for p in list_ports.comports():
        if p.vid == 0x239A and "usbmodem" in p.device:
            return p.device.replace("/dev/tty.", "/dev/cu.")
    sys.exit("no Feather on USB (asleep? press D1)")


def png(path, w, h, rows, scale=3):
    raw = b""
    for row in rows:
        line = b"".join(bytes(px) * scale for px in row)
        raw += (b"\x00" + line) * scale

    def chunk(kind, data):
        body = kind + data
        return struct.pack(">I", len(data)) + body + struct.pack(">I", zlib.crc32(body))

    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w * scale, h * scale, 8, 2, 0, 0, 0))
                + chunk(b"IDAT", zlib.compress(raw)) + chunk(b"IEND", b""))


def main():
    out = sys.argv[1] if len(sys.argv) > 1 else "screen.png"
    keys = sys.argv[2] if len(sys.argv) > 2 else ""
    with serial.Serial(port(), 115200, timeout=3) as s:
        time.sleep(0.3)
        s.reset_input_buffer()
        if keys:
            s.write(keys.encode())
            time.sleep(0.6)
        s.write(b"p")
        w = h = 0
        rows = []
        end = time.time() + 15
        while time.time() < end:
            line = s.readline().decode(errors="replace").strip()
            if line.startswith("#SCREEN"):
                _, w, h = line.split()
                w, h = int(w), int(h)
                rows = []
            elif line == "#END":
                break
            elif w and len(line) == w * 4:
                px = [int(line[i:i + 4], 16) for i in range(0, w * 4, 4)]
                rows.append([((p >> 11) * 255 // 31, ((p >> 5) & 63) * 255 // 63, (p & 31) * 255 // 31) for p in px])
    if not w or len(rows) != h:
        sys.exit("no complete screen came back (%d of %d rows)" % (len(rows), h))
    png(out, w, h, rows)
    print("wrote", out)


if __name__ == "__main__":
    main()
