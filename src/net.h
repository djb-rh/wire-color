// Network-cable mode: which pin of an RJ45 plug does this wire go to?
//
// The plug is drawn the way it is held while the wires go in: seen from the
// cable end, contacts on top, clip underneath, pin 1 on the left.
//
// Only the solid wire of a pair is read. A striped wire is mostly white with a
// thin line of colour, and what the slit sees of it depends on how it lies: on
// the cable measured 2026-12-02 the striped wires came back as blue, white,
// orange or the right colour more or less at random, while all four solid
// wires were right every time. So a pale reading says "striped: read its solid
// mate" (the one it is twisted with), and a solid reading shows both pins of
// the pair.
//
// Nothing in here touches the hardware, so tools/preview can compile it on the
// Mac and draw every screen to a picture.
#pragma once

#include <Adafruit_GFX.h>
#include <stdio.h>

enum NetCol : uint8_t { N_NONE, N_WHITE, N_ORANGE, N_GREEN, N_BLUE, N_BROWN };

struct NetRead {
  NetCol col;
  NetCol alt;  // a second colour it could be, N_NONE when the reading is clear
};

static const char *const NET_NAME[] = {"NO WIRE?", "STRIPED", "ORANGE", "GREEN", "BLUE", "BROWN"};

// Pins are 0..7 here and 1..8 on screen. Odd pins on screen (even here) are the
// striped wires in both standards; T-568A is T-568B with orange and green swapped.
static inline NetCol netPinColour(int pin, bool t568a) {
  static const NetCol B[8] = {N_ORANGE, N_ORANGE, N_GREEN, N_BLUE, N_BLUE, N_GREEN, N_BROWN, N_BROWN};
  NetCol c = B[pin];
  if (t568a) {
    if (c == N_ORANGE) c = N_GREEN;
    else if (c == N_GREEN) c = N_ORANGE;
  }
  return c;
}
static inline bool netPinStriped(int pin) { return (pin & 1) == 0; }
static inline int netPinFor(NetCol c, bool striped, bool t568a) {  // 1..8
  for (int i = 0; i < 8; i++)
    if (netPinColour(i, t568a) == c && netPinStriped(i) == striped) return i + 1;
  return 0;
}

// Set from one Cat cable, 2026-12-02, after a black-wire calibration
// (logs/bench-20261202.csv, 18:09):
//                  hue   sat   bright
//   orange solid     8   0.71   0.34
//   brown solid      5   0.48   0.12
//   green solid    151   0.48   0.20
//   blue solid     219   0.68   0.31
// Only solid wires are meant to be read. A striped wire shows white, colour or
// both, so nothing can be learned from scanning one; a reading that is both
// bright and washed out cannot be a solid wire, and gets "STRIPED" (N_WHITE).
// Orange and brown share a hue and are told apart by brightness.
static inline bool netPale(float s, float v) { return s < 0.15f || (v > 0.25f && s < 0.45f); }
static inline NetRead netClassify(float h, float s, float v) {
  NetRead r = {N_NONE, N_NONE};
  if (v < 0.07f) return r;  // nothing there, or a black wire: the darkest cable wire (brown) is 0.12
  if (netPale(s, v)) {
    r.col = N_WHITE;
    return r;
  }
  if (h >= 320 || h < 55) {
    r.col = v >= 0.19f ? N_ORANGE : N_BROWN;
    if (v > 0.14f && v < 0.26f) r.alt = r.col == N_ORANGE ? N_BROWN : N_ORANGE;
  } else if (h < 190) {
    r.col = N_GREEN;
    if (h > 184) r.alt = N_BLUE;
    else if (h < 61) r.alt = N_ORANGE;
  } else {
    r.col = N_BLUE;
    if (h < 196) r.alt = N_GREEN;
  }
  return r;
}

// ---- drawing ------------------------------------------------------------------
static inline uint16_t net565(int r, int g, int b) {
  return (uint16_t)(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}
static inline uint16_t netShade(NetCol c, int pct) {
  static const uint8_t RGB[6][3] = {{90, 90, 90}, {255, 255, 255}, {255, 125, 0},
                                    {0, 175, 70}, {45, 95, 255},   {150, 85, 35}};
  return net565(RGB[c][0] * pct / 100, RGB[c][1] * pct / 100, RGB[c][2] * pct / 100);
}

// The top face of the plug is a slanted sheet: u runs across the pins in
// pixels, t runs from the cable end (0) back to the contacts (1).
static const int NET_PX = 4, NET_PY = 94;    // front-left corner of the top face
static const int NET_PITCH = 15;             // pixels per pin
static const int NET_DX = 46, NET_DY = 58;   // how far the back edge is shifted
static const int NET_FACE_H = 33;            // height of the cable-end face
static const int NET_COL_X = 182;            // the text column to the right

static inline void netPt(float u, float t, int16_t &x, int16_t &y) {
  x = (int16_t)(NET_PX + u + t * NET_DX + 0.5f);
  y = (int16_t)(NET_PY - t * NET_DY + 0.5f);
}
static inline void netQuad(GFXcanvas16 &g, float u0, float u1, float t0, float t1, uint16_t c) {
  int16_t ax, ay, bx, by, cx, cy, dx, dy;
  netPt(u0, t0, ax, ay);
  netPt(u1, t0, bx, by);
  netPt(u1, t1, cx, cy);
  netPt(u0, t1, dx, dy);
  g.fillTriangle(ax, ay, bx, by, cx, cy, c);
  g.fillTriangle(ax, ay, cx, cy, dx, dy, c);
}
static inline void netEdge(GFXcanvas16 &g, float u, uint16_t c) {
  int16_t ax, ay, bx, by;
  netPt(u, 0, ax, ay);
  netPt(u, 1, bx, by);
  g.drawLine(ax, ay, bx, by, c);
}

static const float NET_WIRE_END = 0.76f, NET_PIN_FROM = 0.80f;

// mark: 0 dimmed, 1 plain, 2 the answer (white frame), 3 the runner-up (yellow frame)
static inline void netWire(GFXcanvas16 &g, int pin, bool t568a, int mark) {
  NetCol c = netPinColour(pin, t568a);
  int pct = mark == 0 ? 28 : 100;
  float u0 = pin * NET_PITCH + 2, u1 = pin * NET_PITCH + NET_PITCH - 2;
  uint16_t col = netShade(c, pct), white = netShade(N_WHITE, pct);
  if (netPinStriped(pin)) {
    const int parts = 6;
    for (int k = 0; k < parts; k++)
      netQuad(g, u0, u1, NET_WIRE_END * k / parts, NET_WIRE_END * (k + 1) / parts, (k & 1) ? col : white);
  } else {
    netQuad(g, u0, u1, 0, NET_WIRE_END, col);
  }
  netQuad(g, u0, u1, NET_PIN_FROM, 1, net565(235 * pct / 100, 185 * pct / 100, 45 * pct / 100));
  if (mark >= 2) {
    uint16_t f = mark == 2 ? 0xFFFF : net565(255, 230, 0);
    netEdge(g, u0 - 1, f);
    netEdge(g, u0 - 2, f);
    netEdge(g, u1 + 1, f);
    netEdge(g, u1 + 2, f);
    int16_t ax, ay, bx, by;
    netPt(u0 - 2, 0, ax, ay);
    netPt(u1 + 2, 0, bx, by);
    g.drawLine(ax, ay, bx, by, f);
    g.drawLine(ax, ay + 1, bx, by + 1, f);
  }
}

static inline void netPinLabel(GFXcanvas16 &g, int pin, int mark) {
  // the row of numbers sits a little beyond the contacts, on the same slant
  const int boxW = 13, boxH = 17, rowY = 17;
  float beyond = (float)(NET_PY - NET_DY - (rowY + boxH / 2)) / NET_DY;
  int16_t cx, cy;
  netPt(pin * NET_PITCH + NET_PITCH / 2.0f, 1 + beyond, cx, cy);
  int x = cx - boxW / 2;
  uint16_t ink = mark == 0 ? net565(110, 110, 110) : 0xFFFF;
  if (mark >= 2) {
    g.fillRect(x, rowY, boxW, boxH, mark == 2 ? 0xFFFF : net565(255, 230, 0));
    ink = 0x0000;
  }
  g.setTextSize(2);
  g.setTextColor(ink);
  g.setCursor(x + 2, rowY + 2);
  g.print((char)('1' + pin));
}

static inline void netPlug(GFXcanvas16 &g, bool t568a, const int mark[8]) {
  const int W = 8 * NET_PITCH;
  const uint16_t line = net565(190, 190, 190);
  int16_t fx1, fy1, bx0, by0, bx1, by1;
  netPt(W, 0, fx1, fy1);
  netPt(0, 1, bx0, by0);
  netPt(W, 1, bx1, by1);

  netQuad(g, 0, W, 0, 1, net565(38, 38, 38));                                       // top face
  g.fillTriangle(fx1, fy1, bx1, by1, bx1, by1 + NET_FACE_H, net565(55, 55, 55));    // side face
  g.fillTriangle(fx1, fy1, bx1, by1 + NET_FACE_H, fx1, fy1 + NET_FACE_H, net565(55, 55, 55));
  g.fillRect(NET_PX, NET_PY, W, NET_FACE_H, net565(80, 80, 80));                    // cable-end face
  g.fillRoundRect(NET_PX + 20, NET_PY + 7, W - 40, NET_FACE_H - 13, 3, 0x0000);     // the opening
  g.fillRoundRect(NET_PX + 26, NET_PY + 10, W - 52, NET_FACE_H - 16, 3, net565(60, 100, 190));  // cable
  g.fillRect(NET_PX + 42, NET_PY + NET_FACE_H, W - 84, 6, net565(120, 120, 120));   // the clip, underneath

  for (int i = 0; i < 8; i++) netWire(g, i, t568a, mark[i]);
  for (int i = 0; i < 8; i++) netPinLabel(g, i, mark[i]);

  g.drawLine(NET_PX, NET_PY, bx0, by0, line);
  g.drawLine(bx0, by0, bx1, by1, line);
  g.drawLine(bx1, by1, fx1, fy1, line);
  g.drawRect(NET_PX, NET_PY, W + 1, NET_FACE_H + 1, line);
  g.drawLine(bx1, by1, bx1, by1 + NET_FACE_H, line);
  g.drawLine(bx1, by1 + NET_FACE_H, fx1, fy1 + NET_FACE_H, line);
}

static inline void netSwatch(GFXcanvas16 &g, int x, int y, NetCol c, bool striped) {
  const int w = 18, h = 25;
  g.fillRect(x, y, w, h, striped ? 0xFFFF : netShade(c, 100));
  if (striped)
    for (int k = 1; k < 5; k += 2) g.fillRect(x, y + k * h / 5, w, h / 5, netShade(c, 100));
  g.drawRect(x - 1, y - 1, w + 2, h + 2, net565(190, 190, 190));
}

static inline void netLines(GFXcanvas16 &g, int x, int y, int size, int step, uint16_t ink,
                            const char *const *lines, int count) {
  g.setTextSize(size);
  g.setTextColor(ink);
  for (int i = 0; i < count; i++) {
    g.setCursor(x, y + i * step);
    g.print(lines[i]);
  }
}

// r == nullptr draws the waiting screen.
static inline void netDraw(GFXcanvas16 &g, bool t568a, const NetRead *r) {
  const uint16_t yellow = net565(255, 230, 0), grey = net565(170, 170, 170);
  int mark[8];
  bool answer = r && r->col >= N_ORANGE;
  for (int i = 0; i < 8; i++) {
    NetCol c = netPinColour(i, t568a);
    mark[i] = !answer ? 1 : c == r->col ? 2 : (r->alt >= N_ORANGE && c == r->alt) ? 3 : 0;
  }

  g.fillScreen(0x0000);
  g.setTextWrap(false);  // the right-hand column runs to the last pixel
  netPlug(g, t568a, mark);

  g.setTextSize(2);
  g.setTextColor(0xFFFF);
  g.setCursor(2, 0);
  g.print(r ? NET_NAME[r->col] : "NETWORK");
  g.setTextSize(1);
  g.setTextColor(grey);
  g.setCursor(140, 4);  // the battery level has the corner
  g.print(t568a ? "T568A" : "T568B");

  const int x = NET_COL_X;
  if (!r) {
    static const char *const help[] = {"D1 read", "", "D2 any", "   wire", "", "hold D2", "  A or B"};
    netLines(g, x, 30, 1, 10, 0xFFFF, help, 7);
  } else if (r->col == N_WHITE) {
    static const char *const turn[] = {"READ", "ITS", "SOLID", "MATE"};
    static const char *const why[] = {"the one", "twisted", "with it"};
    netLines(g, x - 2, 22, 2, 19, yellow, turn, 4);
    netLines(g, x, 102, 1, 10, grey, why, 3);
  } else if (r->col == N_NONE) {
    static const char *const seat[] = {"SEAT", "WIRE,", "READ", "AGAIN"};
    netLines(g, x - 2, 22, 2, 19, yellow, seat, 4);
  } else {
    char digit[2] = {0, 0};
    g.setTextColor(0xFFFF);
    netSwatch(g, x + 4, 30, r->col, false);
    netSwatch(g, x + 4, 72, r->col, true);
    g.setTextSize(4);
    digit[0] = (char)('0' + netPinFor(r->col, false, t568a));
    g.setCursor(x + 30, 28);
    g.print(digit);
    digit[0] = (char)('0' + netPinFor(r->col, true, t568a));
    g.setCursor(x + 30, 70);
    g.print(digit);
    g.setTextSize(1);
    g.setTextColor(grey);
    g.setCursor(x, 59);
    g.print("solid");
    g.setCursor(x, 101);
    g.print("stripe");
    if (r->alt >= N_ORANGE) {
      char a[12], b[12];
      snprintf(a, sizeof a, "or %s", NET_NAME[r->alt]);
      snprintf(b, sizeof b, "%d and %d", netPinFor(r->alt, false, t568a), netPinFor(r->alt, true, t568a));
      const char *const two[] = {a, b};
      netLines(g, x, 114, 1, 10, yellow, two, 2);
    }
  }
  g.setTextWrap(true);
}
