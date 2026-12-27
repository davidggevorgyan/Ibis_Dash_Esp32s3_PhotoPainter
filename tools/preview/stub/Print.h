#pragma once
#include <cstddef>
#include <cstdint>

class Print {
 public:
  virtual size_t write(uint8_t) = 0;
  void print(const char *s) {
    while (*s) write((uint8_t)*s++);
  }
};
