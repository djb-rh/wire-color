"""Append everything the Feather prints to logs/bench-YYYYMMDD.csv.

Keeps going across unplugging and restarts; stops after the given number of
minutes (default 180). An open port also keeps the board from sleeping.

    ~/.platformio/penv/bin/python -u tools/log_serial.py [minutes]
"""
import os
import sys
import time

import serial
from serial.tools import list_ports

HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
minutes = float(sys.argv[1]) if len(sys.argv) > 1 else 180
path = os.path.join(HERE, "logs", time.strftime("bench-%Y%m%d.csv"))
deadline = time.time() + minutes * 60
print("logging to", path)
while time.time() < deadline:
    # the Feather only (Adafruit's USB ID): other boards on USB are not ours to open
    ports = [p.device.replace("/dev/tty.", "/dev/cu.") for p in list_ports.comports()
             if p.vid == 0x239A and "usbmodem" in p.device]
    if not ports:
        time.sleep(1)
        continue
    try:
        with serial.Serial(ports[0], 115200, timeout=1) as s, open(path, "a") as out:
            time.sleep(0.3)
            s.write(b"?")
            while time.time() < deadline:
                line = s.readline().decode(errors="replace").strip()
                if line:
                    out.write(time.strftime("%H:%M:%S,") + line + "\n")
                    out.flush()
    except (OSError, serial.SerialException):
        time.sleep(1)
print("done")
