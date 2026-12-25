// Wire Color Reader firmware.
//
// A pocket tool for people who cannot tell wire colors apart: lay a wire in
// the groove over a TCS34725 color sensor, shut the lid on it, press a button
// and the screen names the color.
//
// Hardware: Adafruit ESP32-S3 Reverse TFT Feather (5691), a TCS34725 breakout
// with its own white LED, a 1200 mAh LiPo cell. Build guide: docs/BUILD.md.
//
// Two modes: "any wire" names the colour; "network" shows an RJ45 plug and
// the two pins a wire of that colour can go to (see net.h).
//
// Buttons (display side of the Feather):
//   D1         take one sample
//   D2 tap     switch between any-wire and network mode
//   D2 held    network mode: T-568B / T-568A (kept in flash)
//   D0 tap     live mode on/off (samples continuously)
//   D0 held    calibrate in three steps, door shut each time: a black wire,
//              a white wire, then nothing. D1 takes each step, D2 cancels.
//
// A reading is (wire - dark) / (white - dark) per channel, where dark comes
// from the black wire, so the stray light inside the nose drops out and black
// reads near zero. The empty groove is kept only to recognise "no wire".
//
// Every sample prints one CSV line on USB serial. Serial also takes one-letter
// commands: ? prints the version, state and CSV header, s takes a sample,
// l switches live mode, m switches mode, a switches T-568A/B, p sends the
// screen as hex (tools/screenshot.py), t and a digit shows a network-mode
// answer without a wire (0 none, 1 white, 2 orange, 3 green, 4 blue, 5 brown,
// 6 orange-or-brown), B restarts into the ROM loader for tools/flash_serial.py.

#include <Arduino.h>
#include <Wire.h>
#include <Preferences.h>
#include <Adafruit_TCS34725.h>
#include <Adafruit_ST7789.h>
#include "driver/rtc_io.h"
#include "esp_sleep.h"
#include "esp32-hal-tinyusb.h"
#include "tusb.h"

#include "net.h"

// ---- wiring -----------------------------------------------------------------
// Sensor board   Feather
//   VIN          3V
//   GND          GND
//   SDA          SDA
//   SCL          SCL
//   LED          D5      (high = lit; the board pulls it high on its own)
static const gpio_num_t PIN_SENSOR_LED = GPIO_NUM_5;
static const bool LED_ON_LEVEL = HIGH;

static const gpio_num_t PIN_D0 = GPIO_NUM_0;  // low when pressed
static const gpio_num_t PIN_D1 = GPIO_NUM_1;  // high when pressed
static const gpio_num_t PIN_D2 = GPIO_NUM_2;  // high when pressed

// Screen rotation: 1 or 3, whichever way up the Feather ends up in the case.
static const uint8_t SCREEN_ROTATION = 3;

static const uint32_t IDLE_SLEEP_MS = 60000;  // only when no serial monitor is open
static const uint32_t WHITE_HOLD_MS = 1500;

// ---- sensor -----------------------------------------------------------------
static const int INTEG_MS = 154;  // full scale is 65535 counts at this setting
static Adafruit_TCS34725 tcs(TCS34725_INTEGRATIONTIME_154MS, TCS34725_GAIN_4X);
static const tcs34725Gain_t GAINS[] = {TCS34725_GAIN_1X, TCS34725_GAIN_4X,
                                       TCS34725_GAIN_16X, TCS34725_GAIN_60X};
static const float GAIN_X[] = {1, 4, 16, 60};
static int gainIdx = 2;
static bool sensorOk = false;
static bool live = false;  // sampling continuously

static Adafruit_ST7789 tft(TFT_CS, TFT_DC, TFT_RST);
static Preferences prefs;

struct Raw {
  uint16_t r, g, b, c;
};

struct Sample {
  Raw lit, dark;
  int gain;         // 1, 4, 16 or 60
  bool saturated;
  float r, g, b;    // lit minus dark, per unit gain
  float R, G, B;    // against the white reference (or the brightest channel)
  float h, s, v;
  int calibrated;   // 0 nothing stored, 1 white only, 2 white and empty groove
  const char *name;
  const char *alt;  // runner-up when the reading sits near a boundary, else ""
  bool noWire;      // matches the stored empty groove
};

// The nose's optics: slit 2 mm above the board, 0.5 wide, no baffle. That was
// cap "2-5N", number 13 of the sixteen tried on the test block; the choice of
// caps is gone (0.5.1) but the name stays in the log so old and new bench logs
// line up, and the calibration keeps the flash keys it had as cap 13.
static const char CAP[] = "2-5N";
#define CAL_SLOT "13"

RTC_DATA_ATTR static bool netMode = false;  // network-cable mode
static bool t568a = false;                  // kept in flash

static float whiteR, whiteG, whiteB;
static float floorR, floorG, floorB;  // dark reference: a black wire, less its own reflection
static bool floorSet;
static bool haveWhite() {
  return whiteR > 0 && whiteG > 0 && whiteB > 0;
}
static bool haveFloor() { return floorSet; }
// The empty groove with the door shut, as raw counts per unit gain. It is not
// zero: the door sends light back through the slit, mostly red. A black wire
// blocks that and reads about 15 % LESS red than nothing at all, and every
// other wire reads more, so "all three channels within 4 % of the stored empty
// reading" picks out an empty groove. Two empty readings an hour apart were
// within 1.1 % of each other (2026-12-02).
static float emptyR, emptyG, emptyB;
static bool emptySet;
static const float EMPTY_TOL = 0.04f;
static bool looksEmpty(float r, float g, float b) {
  return emptySet && fabsf(r - emptyR) <= EMPTY_TOL * emptyR && fabsf(g - emptyG) <= EMPTY_TOL * emptyG &&
         fabsf(b - emptyB) <= EMPTY_TOL * emptyB;
}
static int calStep = 0;  // 0 idle, then waiting for 1 the black wire, 2 white, 3 the empty groove
static float pendR, pendG, pendB;
RTC_DATA_ATTR static uint32_t sampleCount = 0;

static void sensorLed(bool on) {
  digitalWrite(PIN_SENSOR_LED, on ? LED_ON_LEVEL : !LED_ON_LEVEL);
}

// The sensor free-runs, so a value read straight after the light changes can
// come from an integration that started before the change. Two periods later
// the registers hold a clean one.
static Raw readSettled() {
  delay(2 * INTEG_MS + 12);
  Raw x;
  x.c = tcs.read16(TCS34725_CDATAL);
  x.r = tcs.read16(TCS34725_RDATAL);
  x.g = tcs.read16(TCS34725_GDATAL);
  x.b = tcs.read16(TCS34725_BDATAL);
  return x;
}

static void rgbToHsv(float r, float g, float b, float &h, float &s, float &v) {
  float mx = max(r, max(g, b));
  float mn = min(r, min(g, b));
  float d = mx - mn;
  v = mx;
  s = mx > 0 ? d / mx : 0;
  if (d <= 0) {
    h = 0;
  } else if (mx == r) {
    h = 60 * fmodf((g - b) / d, 6);
  } else if (mx == g) {
    h = 60 * ((b - r) / d + 2);
  } else {
    h = 60 * ((r - g) / d + 4);
  }
  if (h < 0) h += 360;
}

// Names from measured wires (2026-11-30, cap 2-5N, empty groove subtracted).
// This sensor and LED pull every hue toward red, so the textbook ranges are
// wrong here: yellow reads 38-41, orange 7-14, red 357-359, pink 347-349,
// blue 203, purple 243-276, a bluish green 176-180. Not yet measured: brown,
// grey, a plain green.
//
// Brightness is the weak number: a 0.5 mm wire reads about 0.4 of a 2 mm one
// of the same colour. So hue decides, and brightness only splits the neutrals.
struct HueBand {
  float from;  // band runs from here up to the next entry
  const char *name;
};
static const HueBand BANDS[] = {
    {1, "ORANGE"}, {24, "YELLOW"}, {75, "GREEN"}, {190, "BLUE"},
    {228, "PURPLE"}, {310, "PINK"}, {335, "RED"},
};
// Red against pink: his red wires read hue 344-358 depending on the wire and
// how it sits; the one (hot) pink ever measured read 347 and was just as
// saturated. The sensor cannot tell those apart, so a hint of "or PINK" came up
// on plain red wires and told him nothing. Red starts at 335 and says RED.
// Red against orange: reds stop at 359, oranges start at 3-4 (a dim, badly
// seated one read 2.9), so that line is at 1 and only 2 degrees either side of
// it earn a runner-up.
static const float ORANGE_FROM = 1;
static const float BLACK_REFLECTS = 0.04f;  // a black wire, as a share of a white one (a guess)
static const float BROWN_BELOW = 0.20f;  // warm hues darker than this are brown
static const int BAND_COUNT = sizeof(BANDS) / sizeof(BANDS[0]);
static const float NEAR_EDGE = 4;  // degrees from a boundary that earn a runner-up

static float edgeTol(float from) { return from == ORANGE_FROM ? 2 : NEAR_EDGE; }
static float hueGap(float a, float b) {
  float d = fabsf(a - b);
  return d > 180 ? 360 - d : d;
}

static const char *nameColour(float h, float s, float v, const char *&alt) {
  alt = "";
  // Dark with hardly any colour in it is a black wire, and gets no runner-up:
  // the calibration black reads 0.04 by construction and a fat black wire read
  // 0.05-0.06, where the hue is noise ("or dark BLUE") and the old neutral rule
  // said GREY. An empty groove no longer reads zero (the reference is a black
  // wire now), so "or no wire" would be wrong here too.
  if (v < 0.05f || (v < 0.10f && s * v < 0.03f)) return "BLACK";
  if (s < 0.15f) {
    if (v > 0.30f) {
      if (v < 0.60f) alt = "or GREY";
      return "WHITE";
    }
    alt = v < 0.15f ? "or BLACK" : "or WHITE";
    return "GREY";
  }
  int i = BAND_COUNT - 1;  // red wraps through 0
  for (int k = 0; k < BAND_COUNT; k++)
    if (h >= BANDS[k].from) i = k;
  int next = (i + 1) % BAND_COUNT, prev = (i + BAND_COUNT - 1) % BAND_COUNT;
  static char buf[20];
  if (v < 0.08f) {
    // barely above an empty groove: the hue is mostly noise (a thin wire that
    // is not seated reads like this), so say black first and the hue second
    snprintf(buf, sizeof buf, "or dark %s", BANDS[i].name);
    alt = buf;
    return "BLACK";
  }
  const char *other = nullptr;
  // hardly any colour in it: a pale wire, or one that is not sitting over the slit
  if (s < 0.25f) other = v > 0.30f ? "WHITE" : "GREY";
  else if (hueGap(h, BANDS[next].from) < edgeTol(BANDS[next].from)) other = BANDS[next].name;
  else if (hueGap(h, BANDS[i].from) < edgeTol(BANDS[i].from)) other = BANDS[prev].name;
  // Brown is dark orange. Against a black-wire reference (2026-12-02) the
  // cable's brown wire reads hue 4.5, saturation 0.48, brightness 0.12; with
  // other references the same wire read anywhere from 354 to 17. Red is the
  // neighbour on that side: his red wire is saturation 0.64-0.70, brightness
  // 0.22-0.31. So brown is any warm hue that is dark, and in red's own hue
  // range it also has to be duller than a red wire. An orange wire of the same
  // size is 0.34 bright and 0.65-0.77 saturated even when it sits badly and
  // reads dim, so brown must be duller than 0.60 as well as dark.
  bool warm = h >= ORANGE_FROM && h < 45;
  bool reddish = h >= 345 || h < ORANGE_FROM;
  if (v < BROWN_BELOW && s >= 0.30f && s < 0.60f && (warm || reddish)) {
    alt = reddish ? "or RED" : v >= 0.15f ? "or ORANGE" : "";
    return "BROWN";
  }
  if (!other && warm && v < 0.26f) other = "BROWN";
  if (other) {
    snprintf(buf, sizeof buf, "or %s", other);
    alt = buf;
  }
  return BANDS[i].name;
}

// Before calibration there is no white to compare with: say only what is safe.
static const char *nameRough(float h, float s) {
  if (s < 0.15f) return "NEUTRAL";
  if (h < 20 || h >= 330) return "RED";
  if (h < 70) return "YELLOW";
  if (h < 170) return "GREEN";
  if (h < 260) return "BLUE";
  return "PURPLE";
}

static Sample takeSample() {
  Sample s{};
  if (!sensorOk) {
    s.name = "NO SENSOR";
    return s;
  }
  sensorLed(true);
  for (int tries = 0; tries < 4; tries++) {
    tcs.setGain(GAINS[gainIdx]);
    s.lit = readSettled();
    uint16_t peak = max(max(s.lit.r, s.lit.g), max(s.lit.b, s.lit.c));
    s.saturated = peak >= 65535;
    if (tries < 3) {
      if (peak > 60000 && gainIdx > 0) { gainIdx--; continue; }
      if (s.lit.c < 4000 && gainIdx < 3) { gainIdx++; continue; }
    }
    break;
  }
  sensorLed(false);
  s.dark = readSettled();
  s.gain = (int)GAIN_X[gainIdx];

  float gx = GAIN_X[gainIdx];
  s.r = max(0, (int)s.lit.r - (int)s.dark.r) / gx;
  s.g = max(0, (int)s.lit.g - (int)s.dark.g) / gx;
  s.b = max(0, (int)s.lit.b - (int)s.dark.b) / gx;

  s.calibrated = haveWhite() ? (haveFloor() ? 2 : 1) : 0;
  s.alt = "";
  if (s.calibrated) {
    float fr = haveFloor() ? floorR : 0, fg = haveFloor() ? floorG : 0,
          fb = haveFloor() ? floorB : 0;
    s.R = max(0.0f, s.r - fr) / max(1e-3f, whiteR - fr);
    s.G = max(0.0f, s.g - fg) / max(1e-3f, whiteG - fg);
    s.B = max(0.0f, s.b - fb) / max(1e-3f, whiteB - fb);
  } else {
    float mx = max(s.r, max(s.g, s.b));
    if (mx <= 0) mx = 1;
    s.R = s.r / mx;
    s.G = s.g / mx;
    s.B = s.b / mx;
  }
  rgbToHsv(s.R, s.G, s.B, s.h, s.s, s.v);
  s.noWire = !s.saturated && s.calibrated == 2 && looksEmpty(s.r, s.g, s.b);
  if (s.saturated) s.name = "TOO BRIGHT";
  else if (s.noWire) {
    s.name = "NO WIRE";
    s.alt = "groove is empty";
  } else if (s.calibrated) s.name = nameColour(s.h, s.s, s.v, s.alt);
  else s.name = nameRough(s.h, s.s);
  sampleCount++;
  return s;
}

static void logSample(const Sample &s) {
  Serial.printf("%lu,%s,%d,%u,%u,%u,%u,%u,%u,%u,%u,%.4f,%.4f,%.4f,%.1f,%.3f,%.3f,%d,%s,%s\n",
                (unsigned long)sampleCount, CAP, s.gain,
                s.lit.r, s.lit.g, s.lit.b, s.lit.c,
                s.dark.r, s.dark.g, s.dark.b, s.dark.c,
                s.R, s.G, s.B, s.h, s.s, s.v, s.calibrated, s.alt, s.name);
}

static GFXcanvas16 cv(240, 135);
// ---- battery -----------------------------------------------------------------
// The Feather carries a MAX17048 fuel gauge on the same I2C bus as the sensor
// (address 0x36). It runs off the cell and keeps counting through deep sleep,
// so it needs no setting up: three registers give volts, percent and the rate
// of change. Older Feathers used an LC709203F at 0x0B instead; that one is only
// reported in the banner, not read.
static const uint8_t GAUGE_ADDR = 0x36;
static bool gaugeFound = false, oldGaugeFound = false, battOk = false;
static float battV = 0, battPct = 0, battRate = 0;  // volts, percent, percent per hour
static uint32_t battAt = 0;

static bool i2cAnswers(uint8_t addr) {
  Wire.beginTransmission(addr);
  return Wire.endTransmission() == 0;
}
static bool gaugeWord(uint8_t reg, uint16_t &out) {
  Wire.beginTransmission(GAUGE_ADDR);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(GAUGE_ADDR, (uint8_t)2) != 2) return false;
  out = (uint16_t)Wire.read() << 8;
  out |= (uint16_t)Wire.read();
  return true;
}
// Is it charging? The gauge's own rate-of-change number lags by a minute or
// more (0.5.9 showed "+" long after the cable was pulled), and the board has no
// pin on the USB supply. What it does know at once is whether a computer is
// talking to it over USB, so that is the first answer. A wall charger never
// talks, so there the gauge's rate is used, unless something has just said the
// cable went away: the computer stopped talking, or the cell voltage dropped
// by 20 mV between two readings five seconds apart.
static bool unplugSeen = false, wasHost = false;
static float lastV = 0;
static bool hostTalking() { return tud_mounted() && !tud_suspended(); }

static void readBattery() {
  battAt = millis();
  battOk = false;
  if (!gaugeFound) return;
  uint16_t v, soc, rate;
  if (!gaugeWord(0x02, v) || !gaugeWord(0x04, soc) || !gaugeWord(0x16, rate)) return;
  battV = v * 78.125e-6f;
  battPct = constrain(soc / 256.0f, 0.0f, 100.0f);
  battRate = (int16_t)rate * 0.208f;
  battOk = battV > 2.5f;  // under that there is no cell on the connector
  if (lastV > 0 && battV < lastV - 0.020f) unplugSeen = true;
  if (lastV > 0 && battV > lastV + 0.020f) unplugSeen = false;
  if (battRate <= 0) unplugSeen = false;  // the gauge has caught up
  lastV = battV;
}
// The "+" means "on external power", which is what he reads it as: 0.5.10 hid
// it at 100 % and he took that for a fault.
static bool charging() { return hostTalking() || (battRate > 1.5f && !unplugSeen); }

// Top right corner of every screen: a battery outline filled to the level, and
// the number beside it. A "+" in front of the number means it is charging.
// Nothing here depends on telling colours apart.
static const int BATT_X = 213, BATT_Y = 3, BATT_W = 21, BATT_H = 10;
static const int CORNER_X = BATT_X - 31, CORNER_Y = BATT_Y - 2, CORNER_W = BATT_W + 35, CORNER_H = BATT_H + 4;
static char battText[8] = "";
static int battFill = -1;

static void drawBattery() {
  if (!battOk) return;
  const int x = BATT_X, y = BATT_Y, w = BATT_W, h = BATT_H;
  bool low = battPct < 15;
  uint16_t ink = low ? ST77XX_YELLOW : ST77XX_WHITE;
  cv.fillRect(CORNER_X, CORNER_Y, CORNER_W, CORNER_H, ST77XX_BLACK);
  cv.drawRect(x, y, w, h, ink);
  cv.fillRect(x + w, y + 3, 2, h - 6, ink);
  battFill = (int)((w - 4) * battPct / 100 + 0.5f);
  if (battFill > 0) cv.fillRect(x + 2, y + 2, battFill, h - 4, ink);
  snprintf(battText, sizeof battText, "%s%d%%", charging() ? "+" : "", (int)(battPct + 0.5f));
  cv.setTextSize(1);
  cv.setTextColor(ink);
  cv.setCursor(x - 3 - 6 * (int)strlen(battText), y + 1);
  cv.print(battText);
  cv.setTextColor(ST77XX_WHITE);
}

// Called every pass of loop(): reads the gauge every five seconds, at once when
// the computer starts or stops talking, and repaints just the corner if what
// it shows has changed. Without this the corner only moved on a button press.
static void batteryTick() {
  bool host = hostTalking();
  bool edge = host != wasHost;
  if (edge) {
    wasHost = host;
    unplugSeen = !host;
  }
  if (!edge && millis() - battAt < 5000) return;
  char before[8];
  strcpy(before, battText);
  int fillBefore = battFill;
  readBattery();
  if (!battOk) return;
  drawBattery();
  if (strcmp(before, battText) == 0 && fillBefore == battFill) return;
  static uint16_t patch[CORNER_W * CORNER_H];
  const uint16_t *px = cv.getBuffer();
  for (int row = 0; row < CORNER_H; row++)
    memcpy(patch + row * CORNER_W, px + (CORNER_Y + row) * cv.width() + CORNER_X, CORNER_W * sizeof(uint16_t));
  tft.drawRGBBitmap(CORNER_X, CORNER_Y, patch, CORNER_W, CORNER_H);
}

static void present() {
  drawBattery();
  tft.drawRGBBitmap(0, 0, cv.getBuffer(), cv.width(), cv.height());
}

static void showMessage(const char *big, const char *small) {
  cv.fillScreen(ST77XX_BLACK);
  cv.setTextColor(ST77XX_WHITE);
  cv.setTextSize(3);
  cv.setCursor(6, 20);
  cv.print(big);
  cv.setTextSize(2);
  cv.setCursor(6, 70);
  cv.print(small);
  present();
}

static void showSample(const Sample &s, bool live) {
  cv.fillScreen(ST77XX_BLACK);
  cv.setTextColor(ST77XX_WHITE);
  cv.setTextSize(strlen(s.name) > 7 ? 3 : 4);  // TOO BRIGHT, NO SENSOR: keep clear of the battery corner
  cv.setCursor(6, 4);
  cv.print(s.name);
  if (s.calibrated < 2) cv.print("?");

  cv.setTextSize(2);
  cv.setTextColor(ST77XX_YELLOW);
  cv.setCursor(6, 40);
  cv.print(s.alt);
  cv.setTextColor(ST77XX_WHITE);
  cv.setCursor(6, 62);
  cv.printf("H%3.0f S%2.0f V%3.0f", s.h, s.s * 100, s.v * 100);
  cv.setCursor(6, 82);
  cv.printf("%5u %5u %5u", s.lit.r, s.lit.g, s.lit.b);
  cv.setCursor(6, 102);
  cv.printf("x%d dark %u", s.gain, s.dark.c);

  cv.setTextSize(1);
  cv.setCursor(6, 124);
  cv.printf("#%lu  %s", (unsigned long)sampleCount,
            live ? "LIVE: D1 stops" : s.calibrated == 2 ? "" : "hold D0 to calibrate");
  present();
}

static void showReady() {
  if (netMode) {
    netDraw(cv, t568a, nullptr);
    present();
    return;
  }
  showMessage("READY", haveWhite() && haveFloor() ? "any wire" : "not calibrated");
  cv.setTextSize(1);
  cv.setCursor(6, 104);
  cv.print("D1 sample     D2 network");
  cv.setCursor(6, 118);
  cv.print("D0 tap live   D0 hold calibrate");
  present();
}

static void showNetAnswer(NetRead r) {
  netDraw(cv, t568a, &r);
  present();
  if (r.col >= N_ORANGE)
    Serial.printf("# net %s: %s, solid %d, stripe %d%s%s\n", t568a ? "T568A" : "T568B", NET_NAME[r.col],
                  netPinFor(r.col, false, t568a), netPinFor(r.col, true, t568a),
                  r.alt >= N_ORANGE ? ", or " : "", r.alt >= N_ORANGE ? NET_NAME[r.alt] : "");
  else
    Serial.printf("# net: %s\n", r.col == N_WHITE ? "striped wire, read its solid mate" : "no wire seen");
}

// Either mode's answer to one sample.
static void showResult(const Sample &s, bool live) {
  if (!netMode || !sensorOk || s.saturated) {
    showSample(s, live);
  } else if (s.calibrated < 2) {
    showMessage("NETWORK", "calibrate first:");
    cv.setCursor(6, 92);
    cv.print("hold D0");
    present();
  } else {
    showNetAnswer(s.noWire ? NetRead{N_NONE, N_NONE} : netClassify(s.h, s.s, s.v));
  }
}

// What is on the screen, as hex, for tools/screenshot.py.
static void dumpScreen() {
  static char line[240 * 4 + 2];
  const uint16_t *px = cv.getBuffer();
  Serial.printf("#SCREEN %d %d\n", cv.width(), cv.height());
  for (int y = 0; y < cv.height(); y++) {
    char *p = line;
    for (int x = 0; x < cv.width(); x++) p += sprintf(p, "%04x", px[y * cv.width() + x]);
    *p++ = '\n';
    Serial.write((const uint8_t *)line, p - line);
  }
  Serial.println("#END");
}

static void loadRefs() {
  prefs.begin("wirecolor", true);
  t568a = prefs.getBool("t568a", false);
  whiteR = prefs.getFloat("r" CAL_SLOT, 0);
  whiteG = prefs.getFloat("g" CAL_SLOT, 0);
  whiteB = prefs.getFloat("b" CAL_SLOT, 0);
  floorSet = prefs.isKey("fr" CAL_SLOT);
  floorR = prefs.getFloat("fr" CAL_SLOT, 0);
  floorG = prefs.getFloat("fg" CAL_SLOT, 0);
  floorB = prefs.getFloat("fb" CAL_SLOT, 0);
  emptySet = prefs.isKey("er" CAL_SLOT);
  emptyR = prefs.getFloat("er" CAL_SLOT, 0);
  emptyG = prefs.getFloat("eg" CAL_SLOT, 0);
  emptyB = prefs.getFloat("eb" CAL_SLOT, 0);
  prefs.end();
}

static void showCalStep() {
  if (calStep == 1) showMessage("CAL 1 of 3", "BLACK wire in,");
  else if (calStep == 2) showMessage("CAL 2 of 3", "white wire in,");
  else showMessage("CAL 3 of 3", "NOTHING in,");
  cv.setTextSize(2);
  cv.setCursor(6, 92);
  cv.print("door shut, press D1");
  cv.setTextSize(1);
  cv.setCursor(6, 122);
  cv.print("D2 cancels");
  present();
}

// One press of D1 while calibrating: the black wire, then white, then the empty groove.
static void calibrateStep() {
  showMessage(calStep == 1 ? "CAL 1 of 3" : calStep == 2 ? "CAL 2 of 3" : "CAL 3 of 3", "reading...");
  Sample s = takeSample();
  if (s.saturated) {
    calStep = 0;
    showMessage("CAL", "too bright, stopped");
    Serial.println("# calibration stopped: saturated");
    return;
  }
  if (calStep == 1) {
    // The dark reference is a BLACK WIRE in the groove with the door shut.
    // History, all 2026-12-02: an empty groove with the door shut reads about
    // 1100/900/250 counts high, because the door sends light back through the
    // slit and a wire lying on the slit blocks it. An empty groove with the
    // door open lets room light in, and two tries differed by 160 counts of
    // blue. Either error is nothing to a bright wire but it is the whole colour
    // of a thin dark one (his small brown read pink, orange or grey depending
    // on the reference). A black wire sits exactly where every other wire
    // sits, needs no darkness, and what is left of its own reflection is the
    // same in all three channels, so it shifts brightness and not hue.
    pendR = s.r;
    pendG = s.g;
    pendB = s.b;
    Serial.printf("# black wire for cap %s: %.2f %.2f %.2f at x%d\n", CAP, s.r, s.g, s.b, s.gain);
    calStep = 2;
    showCalStep();
    return;
  }
  if (calStep == 3) {
    // Black and white were saved at step 2; this only adds the empty groove.
    calStep = 0;
    if (s.r > 0.5f * whiteR || s.g > 0.5f * whiteG || s.b > 0.5f * whiteB) {
      showMessage("CAL", "groove not empty");
      Serial.printf("# empty groove not saved: %.2f %.2f %.2f is too bright\n", s.r, s.g, s.b);
      return;
    }
    emptyR = s.r;
    emptyG = s.g;
    emptyB = s.b;
    emptySet = true;
    prefs.begin("wirecolor", false);
    prefs.putFloat("er" CAL_SLOT, s.r);
    prefs.putFloat("eg" CAL_SLOT, s.g);
    prefs.putFloat("eb" CAL_SLOT, s.b);
    prefs.end();
    showMessage("CAL saved", "");
    Serial.printf("# empty groove for cap %s: %.2f %.2f %.2f at x%d\n", CAP, s.r, s.g, s.b, s.gain);
    return;
  }
  // a white wire should be several times brighter than the black one
  if (s.r < 2 * pendR + 1 || s.g < 2 * pendG + 1 || s.b < 2 * pendB + 1) {
    calStep = 0;
    showMessage("CAL", "white too dim");
    Serial.printf("# calibration stopped: white %.2f %.2f %.2f is not clear of the black wire\n", s.r, s.g, s.b);
    return;
  }
  // black insulation still reflects a little: take that share of white back out
  floorR = max(0.0f, pendR - BLACK_REFLECTS * (s.r - pendR));
  floorG = max(0.0f, pendG - BLACK_REFLECTS * (s.g - pendG));
  floorB = max(0.0f, pendB - BLACK_REFLECTS * (s.b - pendB));
  floorSet = true;
  whiteR = s.r;
  whiteG = s.g;
  whiteB = s.b;
  prefs.begin("wirecolor", false);
  prefs.putFloat("r" CAL_SLOT, s.r);
  prefs.putFloat("g" CAL_SLOT, s.g);
  prefs.putFloat("b" CAL_SLOT, s.b);
  prefs.putFloat("fr" CAL_SLOT, floorR);
  prefs.putFloat("fg" CAL_SLOT, floorG);
  prefs.putFloat("fb" CAL_SLOT, floorB);
  prefs.end();
  Serial.printf("# white reference for cap %s: %.2f %.2f %.2f at x%d\n", CAP, s.r, s.g, s.b, s.gain);
  calStep = 3;  // colours are usable from here; D2 now skips only the empty groove
  showCalStep();
}

static void printBanner() {
  Serial.println("# wire-color " WIRECOLOR_VERSION);
  Serial.printf("# sensor %s, cap %s, mode %s, live %d, buttons D0=%d D1=%d D2=%d\n",
                sensorOk ? "found" : "NOT FOUND", CAP,
                !netMode ? "any wire" : t568a ? "network T568A" : "network T568B", live ? 1 : 0,
                digitalRead(PIN_D0) == LOW, digitalRead(PIN_D1) == HIGH, digitalRead(PIN_D2) == HIGH);
  if (battOk)
    Serial.printf("# battery %.2f V, %.0f %%, %+.1f %%/h, %s (MAX17048)\n", battV, battPct, battRate,
                  charging() ? "charging" : "not charging");
  else Serial.printf("# battery: no reading (MAX17048 %s, LC709203F %s)\n", gaugeFound ? "answers" : "absent",
                     oldGaugeFound ? "answers" : "absent");
  Serial.println("# n,cap,gain,lit_r,lit_g,lit_b,lit_c,dark_r,dark_g,dark_b,dark_c,R,G,B,H,S,V,calibrated,alt,name");
}

static void goToSleep() {
  Serial.println("# sleeping, D1 or D2 wakes");
  Serial.flush();
  if (sensorOk) tcs.disable();
  digitalWrite(TFT_BACKLITE, LOW);
  digitalWrite(TFT_I2C_POWER, LOW);
  digitalWrite(NEOPIXEL_POWER, !NEOPIXEL_POWER_ON);

  // Left floating, the sensor board's own pull-up would light its LED all
  // through sleep, so the pin is held low by the low-power domain.
  rtc_gpio_init(PIN_SENSOR_LED);
  rtc_gpio_set_direction(PIN_SENSOR_LED, RTC_GPIO_MODE_OUTPUT_ONLY);
  rtc_gpio_set_level(PIN_SENSOR_LED, !LED_ON_LEVEL);
  rtc_gpio_hold_en(PIN_SENSOR_LED);

  // D1 and D2 read high when pressed and rely on the chip's pull-downs.
  esp_sleep_pd_config(ESP_PD_DOMAIN_RTC_PERIPH, ESP_PD_OPTION_ON);
  for (gpio_num_t pin : {PIN_D1, PIN_D2}) {
    rtc_gpio_init(pin);
    rtc_gpio_set_direction(pin, RTC_GPIO_MODE_INPUT_ONLY);
    rtc_gpio_pullup_dis(pin);
    rtc_gpio_pulldown_en(pin);
  }
  esp_sleep_enable_ext1_wakeup((1ULL << PIN_D1) | (1ULL << PIN_D2), ESP_EXT1_WAKEUP_ANY_HIGH);
  esp_deep_sleep_start();
}

void setup() {
  bool wokeByButton = esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_EXT1;
  bool wokeBySample = wokeByButton && (esp_sleep_get_ext1_wakeup_status() & (1ULL << PIN_D1));

  rtc_gpio_hold_dis(PIN_SENSOR_LED);
  rtc_gpio_deinit(PIN_SENSOR_LED);
  rtc_gpio_deinit(PIN_D1);
  rtc_gpio_deinit(PIN_D2);

  pinMode(PIN_SENSOR_LED, OUTPUT);
  sensorLed(false);
  pinMode(PIN_D0, INPUT_PULLUP);
  pinMode(PIN_D1, INPUT_PULLDOWN);
  pinMode(PIN_D2, INPUT_PULLDOWN);

  Serial.begin(115200);

  pinMode(TFT_I2C_POWER, OUTPUT);
  digitalWrite(TFT_I2C_POWER, HIGH);
  pinMode(NEOPIXEL_POWER, OUTPUT);
  digitalWrite(NEOPIXEL_POWER, !NEOPIXEL_POWER_ON);
  delay(10);

  tft.init(135, 240);
  tft.setRotation(SCREEN_ROTATION);
  tft.fillScreen(ST77XX_BLACK);
  pinMode(TFT_BACKLITE, OUTPUT);
  digitalWrite(TFT_BACKLITE, HIGH);

  sensorOk = tcs.begin();
  loadRefs();
  gaugeFound = i2cAnswers(GAUGE_ADDR);
  oldGaugeFound = i2cAnswers(0x0B);
  readBattery();

  printBanner();

  if (!sensorOk) {
    showMessage("NO SENSOR", "check the 5 wires");
    Serial.println("# TCS34725 not found on I2C");
  } else if (wokeBySample) {
    Sample s = takeSample();
    logSample(s);
    showResult(s, false);
  } else {
    showReady();
  }
}

void loop() {
  static bool was1 = false, was2 = false, whiteDone = false;  // whiteDone: this hold already acted
  static bool d2Done = false;  // this press of D2 has already acted (or must not)
  static bool first = true;
  static uint32_t d0Since = 0, d2Since = 0;
  static uint32_t lastActivity = millis();
  batteryTick();

  bool b0 = digitalRead(PIN_D0) == LOW;
  bool b1 = digitalRead(PIN_D1) == HIGH;
  bool b2 = digitalRead(PIN_D2) == HIGH;
  uint32_t now = millis();

  if (first) {
    // the press that woke the board is not also a command
    first = false;
    was1 = b1;
    if (b2) {
      d2Since = now ? now : 1;
      d2Done = true;
    }
  }

  if (b0) {
    if (d0Since == 0) d0Since = now;
    if (!whiteDone && now - d0Since >= WHITE_HOLD_MS) {
      whiteDone = true;
      live = false;
      calStep = 1;
      showCalStep();
      lastActivity = millis();
    }
  } else {
    // a tap (released before the hold time) switches live mode
    if (d0Since != 0 && !whiteDone && !calStep && now - d0Since > 30) {
      live = !live;
      lastActivity = now;
      if (!live) showReady();
    }
    d0Since = 0;
    whiteDone = false;
  }

  if (calStep) {
    if (b2 && !was2) {
      calStep = 0;
      d2Since = now ? now : 1;  // this press cancelled; it does not also switch mode
      d2Done = true;
      showReady();
    } else if (b1 && !was1) {
      calibrateStep();
      lastActivity = millis();
    } else if (millis() - lastActivity > IDLE_SLEEP_MS) {
      calStep = 0;
      showReady();
    }
    was1 = b1;
    was2 = b2;
    delay(15);
    return;
  }

  if (b2) {
    if (d2Since == 0) d2Since = now ? now : 1;
    // a long press means something only in network mode; in any-wire mode it
    // is just a slow tap
    if (netMode && !d2Done && now - d2Since >= WHITE_HOLD_MS) {
      d2Done = true;
      t568a = !t568a;
      prefs.begin("wirecolor", false);
      prefs.putBool("t568a", t568a);
      prefs.end();
      live = false;
      lastActivity = now;
      showReady();
    }
  } else {
    if (d2Since != 0 && !d2Done && now - d2Since > 30) {
      netMode = !netMode;
      live = false;
      lastActivity = now;
      showReady();
    }
    d2Since = 0;
    d2Done = false;
  }

  bool remote = false;
  while (Serial.available()) {
    int ch = Serial.read();
    if (ch == '?') printBanner();
    if (ch == 'B') {  // restart into the ROM serial loader, so tools/flash_serial.py needs no boot drive
      showMessage("UPDATING", "firmware over USB");
      Serial.println("# download mode");
      Serial.flush();
      delay(100);
      usb_persist_restart(RESTART_BOOTLOADER);
    }
    if (ch == 's') remote = true;
    if (ch == 'l') {
      live = !live;
      if (!live) showReady();
    }
    if (ch == 'm' || ch == 'a') {
      if (ch == 'm') netMode = !netMode;
      else t568a = !t568a;  // from serial this is not written to flash
      live = false;
      showReady();
      printBanner();
    }
    if (ch == 'p') dumpScreen();
    if (ch == 't') {
      delay(30);
      int d = Serial.read();
      static const NetRead FAKE[] = {{N_NONE, N_NONE},  {N_WHITE, N_NONE}, {N_ORANGE, N_NONE}, {N_GREEN, N_NONE},
                                     {N_BLUE, N_NONE},  {N_BROWN, N_NONE}, {N_ORANGE, N_BROWN}};
      if (d >= '0' && d <= '6') {
        netMode = true;
        live = false;
        showNetAnswer(FAKE[d - '0']);
      }
    }
    lastActivity = millis();
  }

  // in live mode D1 stops it rather than asking for one more sample
  bool press1 = b1 && !was1;
  if (live && press1) {
    live = false;
    press1 = false;
    lastActivity = now;
    showReady();
  }

  if (press1 || live || remote) {
    Sample s = takeSample();
    logSample(s);
    showResult(s, live);
    lastActivity = millis();
  }

  was1 = b1;
  was2 = b2;

  // With a serial monitor open the board stays awake, so logging is not cut off.
  // The minute starts again when the monitor closes: without that the board
  // slept the instant a logger was stopped, before the flasher could reach it.
  static bool hadSerial = false;
  // "Serial" alone is not enough: if the cable is pulled while a program has
  // the port open, the board never hears the port close and would believe in
  // that monitor for ever, and so never sleep (seen 2026-12-02, right after a
  // flash was interrupted by unplugging). A monitor needs a computer talking.
  bool hasSerial = (bool)Serial && hostTalking();
  if (hadSerial && !hasSerial) lastActivity = millis();
  hadSerial = hasSerial;
  if (!live && !hasSerial && millis() - lastActivity > IDLE_SLEEP_MS) goToSleep();

  delay(15);
}
