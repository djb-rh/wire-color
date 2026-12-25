"""Draw docs/img/wiring.svg: the five wires between the Feather and the sensor.

Pad positions come from Adafruit's published board file for the ESP32-S3
Reverse TFT Feather (mm from the USB end, seen from the side WITHOUT the
screen). Every wire carries a text label, so the picture never depends on
telling the colors apart.

    python3 tools/wiring_diagram.py            writes docs/img/wiring.svg
    rsvg-convert -w 2000 docs/img/wiring.svg -o docs/img/wiring.png
"""
import os

HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(HERE, "docs", "img", "wiring.svg")

W, H = 1240, 800
S = 13.0                      # px per mm for the Feather
FX, FY = 70, 270              # Feather's top-left corner
FLEN, FWID = 50.8, 22.86

# wire: color name, hex, text color on the label
RED = ("red", "#D55E00")
BLACK = ("black", "#1A1A1A")
BLUE = ("blue", "#0072B2")
YELLOW = ("yellow", "#F2C200")
GREEN = ("green", "#009E73")

TOP = ["BAT", "EN", "USB", "13", "12", "11", "10", "9", "6", "5", "SCL", "SDA"]
BOTTOM = ["RST", "3V", "3V", "GND", "A0", "A1", "A2", "A3", "A4", "A5",
          "SCK", "MO", "MI", "RX", "TX", "DB"]
SENSOR = ["LED", "INT", "SDA", "SCL", "3V3", "GND", "VIN"]


def fx(mm):
    return FX + mm * S


def fy(mm_from_top):
    return FY + mm_from_top * S


top_x = {n: fx(16.51 + 2.54 * i) for i, n in enumerate(TOP)}
bot_x = [fx(6.35 + 2.54 * i) for i in range(len(BOTTOM))]
TOP_Y, BOT_Y = fy(1.27), fy(21.59)

SX, SY, SW, SH = 900, 150, 264, 260          # sensor board
PITCH = 33
sen_y = {n: SY + 31 + PITCH * i for i, n in enumerate(SENSOR)}
SEN_X = SX + 18

out = []
add = out.append


def text(x, y, s, size=15, anchor="middle", weight="normal", fill="#222", extra=""):
    add('<text x="%.1f" y="%.1f" font-size="%d" text-anchor="%s" font-weight="%s" fill="%s" %s>%s</text>'
        % (x, y, size, anchor, weight, fill, extra, s))


def pad(x, y, used=None):
    if used:
        add('<circle cx="%.1f" cy="%.1f" r="13" fill="%s" stroke="#111" stroke-width="1.5"/>' % (x, y, used[1]))
    add('<circle cx="%.1f" cy="%.1f" r="8.5" fill="#D9B24C" stroke="#7A5C12" stroke-width="1.2"/>' % (x, y))
    add('<circle cx="%.1f" cy="%.1f" r="3.6" fill="#fff" stroke="#7A5C12" stroke-width="0.8"/>' % (x, y))


def wire(points, color, hop=None):
    """Right-angled wire through points; hop = (x, y) where it jumps another wire."""
    d = "M %.1f %.1f" % points[0]
    for (x0, y0), (x1, y1) in zip(points, points[1:]):
        if hop and y0 == y1 == hop[1] and min(x0, x1) < hop[0] < max(x0, x1):
            r = 11
            d += " L %.1f %.1f A %d %d 0 0 1 %.1f %.1f" % (hop[0] - r, y0, r, r, hop[0] + r, y0)
        d += " L %.1f %.1f" % (x1, y1)
    add('<path d="%s" fill="none" stroke="#111" stroke-width="9.5" stroke-linejoin="round" stroke-linecap="round"/>' % d)
    add('<path d="%s" fill="none" stroke="%s" stroke-width="6.5" stroke-linejoin="round" stroke-linecap="round"/>' % (d, color[1]))


def tag(x, y, s, color, anchor="middle"):
    """A wire's name on a white plate with a swatch of its color."""
    w = 9.2 * len(s) + 40
    x0 = x - w / 2 if anchor == "middle" else x
    add('<rect x="%.1f" y="%.1f" width="%.1f" height="26" rx="5" fill="#fff" stroke="#111" stroke-width="1.2"/>' % (x0, y - 13, w))
    add('<rect x="%.1f" y="%.1f" width="16" height="16" rx="3" fill="%s" stroke="#111" stroke-width="1"/>' % (x0 + 6, y - 8, color[1]))
    text(x0 + 30, y + 5.5, s, 15, "start", "bold")


add('<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 %d %d" width="%d" height="%d" '
    'font-family="Helvetica, Arial, sans-serif">' % (W, H, W, H))
add('<rect width="%d" height="%d" fill="#FBFBF8"/>' % (W, H))
text(W / 2, 44, "Wire Color Reader: wiring", 30, weight="bold")
text(W / 2, 72, "Five wires from the Feather to the sensor. The battery just plugs in. "
     "Every wire is named in words, so any color of wire will do.", 16, fill="#444")

# ---- battery ---------------------------------------------------------------
bx, by, bw, bh = 70, 100, 230, 96
add('<rect x="%d" y="%d" width="%d" height="%d" rx="10" fill="#C9CDD2" stroke="#555" stroke-width="2"/>' % (bx, by, bw, bh))
add('<rect x="%d" y="%d" width="22" height="%d" fill="#E2B93B" stroke="#555" stroke-width="1.5"/>' % (bx + bw - 22, by, bh))
text(bx + (bw - 22) / 2, by + 42, "LiPo battery", 19, weight="bold")
text(bx + (bw - 22) / 2, by + 66, "3.7 V, 1200 mAh", 15, fill="#333")
jx0, jx1 = fx(6.84), fx(14.75)
jmid = (jx0 + jx1) / 2
for dx, c in ((-12, "#D55E00"), (12, "#1A1A1A")):
    wire([(bx + bw - 60 + dx, by + bh), (bx + bw - 60 + dx, by + bh + 26), (jmid + dx, by + bh + 26), (jmid + dx, FY + 6)], ("", c))
text(jmid + 62, by + bh + 31, "plugs in, no soldering", 14, "start", fill="#444")

# ---- Feather ---------------------------------------------------------------
add('<rect x="%.1f" y="%.1f" width="%.1f" height="%.1f" rx="16" fill="#1E2A38" stroke="#0B1118" stroke-width="2.5"/>'
    % (FX, FY, FLEN * S, FWID * S))
# USB-C, battery socket, STEMMA QT, module, reset button, mounting holes
add('<rect x="%.1f" y="%.1f" width="%.1f" height="%.1f" rx="6" fill="#B9BEC5" stroke="#555" stroke-width="1.5"/>'
    % (fx(-1.2), fy(11.43 - 4.47), 8.5 * S, 8.94 * S))
text(fx(3.0), fy(11.43) + 5, "USB-C", 14, weight="bold")
add('<rect x="%.1f" y="%.1f" width="%.1f" height="%.1f" rx="4" fill="#EFEAD8" stroke="#555" stroke-width="1.5"/>'
    % (jx0, fy(0.41), (14.75 - 6.84) * S, 7.6 * S))
text(jmid, fy(4.9), "battery", 13, weight="bold")
text(jmid, fy(6.3), "socket", 13, weight="bold")
add('<rect x="%.1f" y="%.1f" width="%.1f" height="%.1f" rx="3" fill="#3A4656" stroke="#8C98A8" stroke-width="1.2"/>'
    % (fx(23.6 - 2.2), fy(11.43 - 3.0), 4.4 * S, 6.0 * S))
text(fx(23.6), fy(16.6), "STEMMA QT (not used)", 12, fill="#C9D3DF")
add('<rect x="%.1f" y="%.1f" width="%.1f" height="%.1f" rx="4" fill="#AEB4BC" stroke="#555" stroke-width="1.5"/>'
    % (fx(38.35 - 7.0), fy(11.43 - 6.3), 14.0 * S, 12.6 * S))
text(fx(38.35), fy(11.0), "ESP32-S3", 15, weight="bold")
text(fx(38.35), fy(12.9), "module", 13)
add('<rect x="%.1f" y="%.1f" width="%.1f" height="%.1f" rx="3" fill="#D8DCE2" stroke="#555" stroke-width="1.2"/>'
    % (fx(10.8 - 2.3), fy(22.86 - 5.33 - 1.4), 4.6 * S, 2.8 * S))
text(fx(10.8), fy(22.86 - 5.33) + 4.5, "reset", 12)
for my in (2.54, 20.32):
    add('<circle cx="%.1f" cy="%.1f" r="14" fill="#FBFBF8" stroke="#8C98A8" stroke-width="2"/>' % (fx(2.54), fy(my)))

used_top = {"5": GREEN, "SCL": YELLOW, "SDA": BLUE}
for n in TOP:
    pad(top_x[n], TOP_Y, used_top.get(n))
    u = n in used_top
    text(top_x[n], TOP_Y + 31, "D5" if n == "5" else n, 13 if u else 11, weight="bold" if u else "normal",
         fill="#fff" if u else "#9FB0C3")
used_bot = {2: RED, 3: BLACK}
for i, n in enumerate(BOTTOM):
    pad(bot_x[i], BOT_Y, used_bot.get(i))
    u = i in used_bot
    text(bot_x[i], BOT_Y - 20, n, 13 if u else 11, weight="bold" if u else "normal",
         fill="#fff" if u else "#9FB0C3")
text(FX + FLEN * S / 2, FY + FWID * S + 128, "Adafruit ESP32-S3 Reverse TFT Feather", 19, weight="bold")
text(FX + FLEN * S / 2, FY + FWID * S + 152, "seen from the BACK: the side without the screen", 15, fill="#444")

# ---- sensor ----------------------------------------------------------------
add('<rect x="%d" y="%d" width="%d" height="%d" rx="26" fill="#7A2E8E" stroke="#3E1349" stroke-width="2.5"/>' % (SX, SY, SW, SH))
for (hx, hy) in ((SX + SW - 30, SY + 32), (SX + SW - 30, SY + SH - 32)):
    add('<circle cx="%d" cy="%d" r="15" fill="#FBFBF8" stroke="#C9A6D3" stroke-width="3"/>' % (hx, hy))
add('<rect x="%d" y="%d" width="30" height="30" rx="3" fill="#E9E4D0" stroke="#333" stroke-width="1.5"/>' % (SX + 150, SY + 104))
add('<rect x="%d" y="%d" width="12" height="12" fill="#2B2B2B"/>' % (SX + 159, SY + 113))
text(SX + 165, SY + 96, "sensor", 13, fill="#fff")
add('<rect x="%d" y="%d" width="30" height="30" rx="3" fill="#FFF3A0" stroke="#333" stroke-width="1.5"/>' % (SX + 150, SY + 150))
text(SX + 165, SY + 199, "white LED", 13, fill="#fff")
used_sen = {"LED": GREEN, "SDA": BLUE, "SCL": YELLOW, "GND": BLACK, "VIN": RED}
for n in SENSOR:
    pad(SEN_X, sen_y[n], used_sen.get(n))
    u = n in used_sen
    text(SEN_X + 22, sen_y[n] + 5.5, n if u else n + "  (not used)", 16 if u else 12, "start",
         "bold" if u else "normal", "#fff" if u else "#E3CDEA")
text(SX + SW / 2, SY + SH + 30, "TCS34725 color sensor board", 19, weight="bold")
text(SX + SW / 2, SY + SH + 53, "seen from the FRONT: the side with the parts", 15, fill="#444")
text(SX + SW / 2, SY + SH + 75, "Go by the names printed beside the pads.", 15, fill="#444")

# ---- wires -----------------------------------------------------------------
x5, xscl, xsda = top_x["5"], top_x["SCL"], top_x["SDA"]
wire([(x5, TOP_Y), (x5, 112), (866, 112), (866, sen_y["LED"]), (SEN_X, sen_y["LED"])], GREEN)
wire([(xscl, TOP_Y), (xscl, 146), (834, 146), (834, sen_y["SCL"]), (SEN_X, sen_y["SCL"])], YELLOW)
wire([(xsda, TOP_Y), (xsda, 180), (800, 180), (800, sen_y["SDA"]), (SEN_X, sen_y["SDA"])], BLUE,
     hop=(834, sen_y["SDA"]))
x3v, xgnd = bot_x[2], bot_x[3]
wire([(xgnd, BOT_Y), (xgnd, 612), (817, 612), (817, sen_y["GND"]), (SEN_X, sen_y["GND"])], BLACK)
wire([(x3v, BOT_Y), (x3v, 648), (851, 648), (851, sen_y["VIN"]), (SEN_X, sen_y["VIN"])], RED)

tag(700, 112, "D5 to LED", GREEN)
tag(726, 146, "SCL to SCL", YELLOW)
tag(726, 180, "SDA to SDA", BLUE)
tag(560, 612, "GND to GND", BLACK)
tag(520, 648, "3V to VIN", RED)

# re-draw the used pads' holes on top of the wire ends
for x, y in ((x5, TOP_Y), (xscl, TOP_Y), (xsda, TOP_Y), (x3v, BOT_Y), (xgnd, BOT_Y)):
    add('<circle cx="%.1f" cy="%.1f" r="3.6" fill="#fff" stroke="#111" stroke-width="1"/>' % (x, y))
for n in used_sen:
    add('<circle cx="%.1f" cy="%.1f" r="3.6" fill="#fff" stroke="#111" stroke-width="1"/>' % (SEN_X, sen_y[n]))

# ---- table -----------------------------------------------------------------
tx, ty = 884, 520
rows = [("Feather pad", "Sensor pad", "Carries", None),
        ("3V", "VIN", "power", RED), ("GND", "GND", "ground", BLACK),
        ("SDA", "SDA", "data", BLUE), ("SCL", "SCL", "clock", YELLOW),
        ("D5", "LED", "lamp on/off", GREEN)]
add('<rect x="%d" y="%d" width="330" height="%d" rx="8" fill="#fff" stroke="#999" stroke-width="1.5"/>' % (tx - 14, ty - 26, 34 * len(rows) + 16))
for i, (a, b, c, col) in enumerate(rows):
    y = ty + 34 * i
    head = col is None
    if col:
        add('<rect x="%d" y="%d" width="16" height="16" rx="3" fill="%s" stroke="#111" stroke-width="1"/>' % (tx, y - 13, col[1]))
    text(tx + 26, y, a, 15, "start", "bold" if not head else "normal", "#666" if head else "#111")
    text(tx + 128, y, b, 15, "start", "bold" if not head else "normal", "#666" if head else "#111")
    text(tx + 226, y, c, 15, "start", fill="#666" if head else "#333")
text(tx - 14, ty + 34 * len(rows) + 12, "The SDA wire hops over the SCL wire in this picture.", 13, "start", fill="#555")
text(tx - 14, ty + 34 * len(rows) + 30, "They must not touch each other.", 13, "start", fill="#555")

add('</svg>')
os.makedirs(os.path.dirname(OUT), exist_ok=True)
with open(OUT, "w") as f:
    f.write("\n".join(out) + "\n")
print("wrote", os.path.relpath(OUT, HERE))
