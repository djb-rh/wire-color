#pragma once
#include <stdint.h>
#include <stdio.h>
#include <stddef.h>
class Print {
 public:
  virtual ~Print() {}
  virtual size_t write(uint8_t) = 0;
  size_t print(const char *s) {
    size_t n = 0;
    while (*s) n += write((uint8_t)*s++);
    return n;
  }
  size_t print(char c) { return write((uint8_t)c); }
  size_t print(int v) {
    char b[16];
    snprintf(b, sizeof b, "%d", v);
    return print(b);
  }
};
