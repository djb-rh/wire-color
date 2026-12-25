"""Flash the Feather through its UF2 boot drive, then ask the firmware who it is.

The board does not drop into download mode on its own, so: double-tap its
reset button, the FTHRS3BOOT drive appears, and this script does the rest.

    ~/.platformio/penv/bin/python tools/flash_uf2.py [seconds to wait for the drive]
"""
import glob
import os
import struct
import sys
import time

HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BIN = os.path.join(HERE, ".pio/build/feather/firmware.bin")
UF2 = os.path.join(HERE, ".pio/build/feather/firmware.uf2")
FAMILY_ESP32S3 = 0xC47E5767


def make_uf2(data, family):
    blocks = (len(data) + 255) // 256
    out = bytearray()
    for n in range(blocks):
        chunk = data[n * 256:(n + 1) * 256]
        head = struct.pack("<IIIIIIII", 0x0A324655, 0x9E5D5157, 0x2000, n * 256,
                           256, n, blocks, family)
        out += head + chunk.ljust(476, b"\0") + struct.pack("<I", 0x0AB16F30)
    return bytes(out)


def find_drive():
    for info in glob.glob("/Volumes/*/INFO_UF2.TXT"):
        try:
            text = open(info, errors="replace").read()
        except OSError:
            continue
        if "ESP32S3" in text.upper().replace("-", "") or "Feather" in text:
            return os.path.dirname(info), text
    return None, None


def main():
    wait = int(sys.argv[1]) if len(sys.argv) > 1 else 300
    with open(BIN, "rb") as f:
        uf2 = make_uf2(f.read(), FAMILY_ESP32S3)
    with open(UF2, "wb") as f:
        f.write(uf2)
    print("built %s (%d bytes)" % (os.path.relpath(UF2, HERE), len(uf2)))

    deadline = time.time() + wait
    drive = None
    while time.time() < deadline:
        drive, info = find_drive()
        if drive:
            break
        time.sleep(1)
    if not drive:
        sys.exit("no UF2 boot drive appeared in %d s" % wait)
    print("boot drive:", drive)
    print(info.strip())

    try:
        with open(os.path.join(drive, "firmware.uf2"), "wb") as f:
            f.write(uf2)
            f.flush()
            os.fsync(f.fileno())
    except OSError as e:
        # the board restarts as soon as the last block lands, which can fail the close
        print("copy ended with:", e)
    print("copied; waiting for the board to come back")

    import serial
    deadline = time.time() + 40
    while time.time() < deadline:
        time.sleep(1)
        if find_drive()[0]:
            continue
        ports = glob.glob("/dev/cu.usbmodem*")
        if not ports:
            continue
        time.sleep(2)
        try:
            with serial.Serial(ports[0], 115200, timeout=0.5) as s:
                s.write(b"?")
                reply = b""
                end = time.time() + 3
                while time.time() < end:
                    reply += s.read(256)
            print("port:", ports[0])
            print(reply.decode(errors="replace").strip() or "(no reply to ?)")
            return
        except OSError as e:
            print("serial:", e)
    sys.exit("the board did not come back on serial")


if __name__ == "__main__":
    main()
