// Host stand-in for Arduino.h: just enough for Adafruit GFX and the layouts.
#pragma once
#include <math.h>

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#define PROGMEM
#define radians(d) ((d) * 0.0174532925f)
#define pgm_read_byte(a) (*(const unsigned char *)(a))
#define pgm_read_word(a) (*(const unsigned short *)(a))
#define pgm_read_dword(a) (*(const uintptr_t *)(a))  // also reads 64-bit pointers

typedef bool boolean;
class __FlashStringHelper;

class String {
 public:
  std::string s;
  unsigned length() const { return s.size(); }
  const char *c_str() const { return s.c_str(); }
};

#include "Print.h"
