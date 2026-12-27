#pragma once
#include <string>

// Just enough of Arduino's String to run settings_store.cpp on a computer.
struct String : std::string {
  using std::string::string;
  String() {}
  String(const std::string &text) : std::string(text) {}
};
