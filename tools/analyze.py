"""Tabulate a bench log per cap.

    python3 tools/analyze.py logs/bench-YYYYMMDD.csv \
        --order empty,white,yellow,black,purple,pink,red,green,orange

--order is what was in the groove for each D1 press on a cap, in order.
"empty" is the lid on an empty groove: the stray light inside the cap. With an
empty reading the wires are shown with that floor taken off; without one they
are shown raw and the black wire stands in for the floor.

A cap whose number of readings does not match the order is printed as a plain
numbered list instead, so stray presses can be picked out by eye
(--drop 36,65-73 removes sample numbers before grouping).
"""
import argparse
import colorsys
import math

PAIRS = [("pink", "red"), ("red", "orange"), ("orange", "green"),
         ("orange", "yellow"), ("purple", "black"), ("green", "black")]


def parse(path, drop):
    """[(cap, [sample, ...])] in the order the caps were used."""
    groups = []
    for raw in open(path, errors="replace"):
        parts = raw.strip().split(",")
        if len(parts) < 20 or parts[1].startswith("#"):
            continue
        try:
            n = int(parts[1])
            gain = float(parts[3])
            lit = [float(x) for x in parts[4:8]]
            dark = [float(x) for x in parts[8:12]]
        except ValueError:
            continue                      # a garbled line
        if n in drop:
            continue
        net = [(l - d) / gain for l, d in zip(lit, dark)][:3]
        s = {"n": n, "time": parts[0], "net": net, "gain": gain, "name": parts[-1]}
        if not groups or groups[-1][0] != parts[2]:
            groups.append((parts[2], []))
        groups[-1][1].append(s)
    return groups


def hsv(rgb):
    m = max(max(rgb), 1e-9)
    h, s, _ = colorsys.rgb_to_hsv(*[max(0.0, c) / m for c in rgb])
    return h * 360, s


def chroma(rgb):
    t = sum(max(0.0, c) for c in rgb) or 1e-9
    return [max(0.0, c) / t for c in rgb]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("log")
    ap.add_argument("--order", required=True)
    ap.add_argument("--drop", default="")
    a = ap.parse_args()
    order = a.order.split(",")
    drop = set()
    for piece in filter(None, a.drop.split(",")):
        lo, _, hi = piece.partition("-")
        drop.update(range(int(lo), int(hi or lo) + 1))

    summary = []
    for cap, samples in parse(a.log, drop):
        print("\n== cap %s  (%d readings)" % (cap, len(samples)))
        if len(samples) != len(order):
            for s in samples:
                print("   #%-4d %s  x%-2d  %8.1f %8.1f %8.1f  %s"
                      % (s["n"], s["time"], s["gain"], *s["net"], s["name"]))
            print("   expected %d readings: use --drop to remove the strays" % len(order))
            continue
        by = dict(zip(order, samples))
        floor = by["empty"]["net"] if "empty" in by else [0, 0, 0]
        white = [w - f for w, f in zip(by["white"]["net"], floor)]
        if "empty" in by:
            print("   stray light %6.1f %6.1f %6.1f  = %2.0f%% of the white reading"
                  % (*floor, 100 * sum(floor) / sum(by["white"]["net"])))
        print("   white       %6.1f %6.1f %6.1f  counts per unit gain" % tuple(white))
        rel = {}
        for name in order:
            if name == "empty":
                continue
            r = [(c - f) / w for c, f, w in zip(by[name]["net"], floor, white)]
            rel[name] = r
            h, s = hsv(r)
            print("   %-7s %5.2f %5.2f %5.2f   hue %5.1f  sat %4.2f  bright %4.2f   #%d"
                  % (name, *r, h, s, max(r), by[name]["n"]))
        gaps = []
        for p, q in PAIRS:
            if p in rel and q in rel:
                # distance in colour (brightness removed) plus a share of the brightness gap
                d = math.dist(chroma(rel[p]), chroma(rel[q]))
                b = abs(max(rel[p]) - max(rel[q]))
                gaps.append((p, q, d, b))
                print("   %-6s vs %-6s  colour gap %.3f  brightness gap %.2f" % (p, q, d, b))
        black = max(rel["black"]) if "black" in rel else float("nan")
        worst = min(gaps, key=lambda g: g[2] + 0.3 * g[3]) if gaps else None
        summary.append((cap, sum(white) / 3, black, worst))

    if summary:
        print("\n== summary")
        print("   cap     white   black   closest pair")
        for cap, w, k, worst in summary:
            tail = "%s/%s %.3f" % worst[:3] if worst else "-"
            print("   %-6s %6.0f   %4.0f%%   %s" % (cap, w, 100 * k, tail))


if __name__ == "__main__":
    main()
