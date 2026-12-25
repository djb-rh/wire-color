"""Flash the Feather over its serial port: no boot drive, so no macOS
"disk not ejected properly" warning and no double-tap.

The running firmware is asked to restart into the chip's ROM loader (serial
command B from 0.3.1 on, the 1200 baud touch before that), esptool writes the
app at 0x10000 and restarts the chip, then the new firmware says who it is.

    pio run
    ~/.platformio/penv/bin/python -u tools/flash_serial.py [seconds to wait for the board]

The board must be awake (press D1 if the screen is dark). Exit code 2 means it
never reached the ROM loader: fall back to tools/flash_uf2.py.

Other Espressif boards on USB (a StopWatch, a Tab5) show the same 303a ID as
the Feather's ROM loader. Only a loader port that APPEARS after the Feather was
asked to restart is written to; one that was there beforehand is left alone.
A Feather already sitting in its loader needs the port named:
    flash_serial.py 300 /dev/cu.usbmodemXXXX
"""
import os
import subprocess
import sys
import termios
import time

import serial
from serial.tools import list_ports

HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BIN = os.path.join(HERE, ".pio/build/feather/firmware.bin")
APP_OFFSET = "0x10000"          # ota_0 in tinyuf2-partitions-4MB.csv
VID_ADAFRUIT = 0x239A           # the firmware's own USB serial port
VID_ESPRESSIF = 0x303A          # the ROM loader's


def ports_for(vid):
    return [p.device.replace("/dev/tty.", "/dev/cu.")
            for p in list_ports.comports()
            if p.vid == vid and "usbmodem" in p.device]


def port_for(vid, skip=()):
    for port in ports_for(vid):
        if port not in skip:
            return port
    return None


def wait_for(vid, seconds, skip=()):
    end = time.time() + seconds
    while time.time() < end:
        port = port_for(vid, skip)
        if port:
            return port
        time.sleep(0.5)
    return None


def on_the_bus():
    return ["%s %04x:%04x %s" % (p.device, p.vid, p.pid, p.product)
            for p in list_ports.comports() if p.vid]


def ask_for_loader(port, others):
    """Both ways of asking; the firmware answers whichever it knows.
    Returns the loader's port: an Espressif one that was not there before."""
    try:
        with serial.Serial(port, 115200, timeout=0.5) as s:
            s.write(b"B")
            s.flush()
            time.sleep(0.5)
    except (OSError, termios.error) as e:
        print("B command:", e)       # the port going away mid-write is the board restarting
    loader = wait_for(VID_ESPRESSIF, 4, others)
    if loader:
        return loader
    port = port_for(VID_ADAFRUIT)
    if port:
        try:
            s = serial.Serial()
            s.port = port
            s.baudrate = 1200
            s.open()
            time.sleep(0.2)
            s.close()
        except (OSError, termios.error) as e:
            print("1200 baud touch:", e)   # same: it restarted under us
    return wait_for(VID_ESPRESSIF, 8, others)


def main():
    wait = int(sys.argv[1]) if len(sys.argv) > 1 else 300
    if not os.path.exists(BIN):
        sys.exit("no %s: run pio run first" % os.path.relpath(BIN, HERE))

    loader = sys.argv[2] if len(sys.argv) > 2 else None
    if not loader:
        app = wait_for(VID_ADAFRUIT, wait)
        if not app:
            sys.exit("the board never showed up on USB in %d s (asleep? press D1)" % wait)
        print("firmware port:", app)
        time.sleep(1.5)              # let the port settle after a wake-up
        others = ports_for(VID_ESPRESSIF)   # someone else's boards: never written to
        if others:
            print("leaving alone:", ", ".join(others))
        loader = ask_for_loader(app, others)
        if not loader:
            print("on USB now:", on_the_bus())
            print("the board did not enter the ROM loader")
            sys.exit(2)
    print("ROM loader port:", loader)
    time.sleep(1)

    cmd = [sys.executable, "-m", "esptool", "--chip", "esp32s3", "--port", loader,
           "--before", "no-reset", "--after", "watchdog-reset",
           "write-flash", APP_OFFSET, BIN]
    done = subprocess.run(cmd)
    if done.returncode:
        sys.exit("esptool failed (%d); press reset once to get the old firmware back"
                 % done.returncode)

    app = wait_for(VID_ADAFRUIT, 30)
    if not app:
        print("on USB now:", on_the_bus())
        sys.exit("written, but the board did not restart on its own: press reset once")
    time.sleep(2)
    with serial.Serial(app, 115200, timeout=0.5) as s:
        s.write(b"?")
        reply = b""
        end = time.time() + 3
        while time.time() < end:
            reply += s.read(256)
    print("port:", app)
    print(reply.decode(errors="replace").strip() or "(no reply to ?)")


if __name__ == "__main__":
    main()
