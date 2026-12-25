// Just enough of Arduino for Adafruit_GFX to compile on the Mac (tools/preview).
#pragma once
#include <math.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define PROGMEM
#define radians(d) ((d) * 0.017453292519943295)
#define degrees(r) ((r) * 57.29577951308232)
typedef bool boolean;
class __FlashStringHelper;
class String {
 public:
  String(const char *s = "") : s_(s) {}
  const char *c_str() const { return s_; }
  unsigned length() const { return (unsigned)strlen(s_); }
 private:
  const char *s_;
};
#include "Print.h"
