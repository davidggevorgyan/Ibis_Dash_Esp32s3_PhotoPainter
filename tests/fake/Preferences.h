#pragma once
#include <map>

#include "Arduino.h"

// Flash storage kept in memory.
class Preferences {
 public:
  static std::map<std::string, String> strings;
  static std::map<std::string, float> floats;
  static std::map<std::string, int> ints;
  static bool unavailable;  // storage cannot be opened
  static bool stuck;        // nothing can be removed

  bool begin(const char *, bool) { return !unavailable; }
  void end() {}
  bool isKey(const char *key) { return strings.count(key) > 0; }
  bool remove(const char *key) { return !stuck && strings.erase(key) > 0; }
  bool clear() {
    if (stuck) return false;
    strings.clear();
    floats.clear();
    ints.clear();
    return true;
  }
  String getString(const char *key, const char *fallback) { return get(strings, key, String(fallback)); }
  float getFloat(const char *key, float fallback) { return get(floats, key, fallback); }
  int getInt(const char *key, int fallback) { return get(ints, key, fallback); }
  size_t putString(const char *key, const String &value) { return strings[key] = value, value.length(); }
  size_t putFloat(const char *key, float value) { return floats[key] = value, sizeof(value); }
  size_t putInt(const char *key, int value) { return ints[key] = value, sizeof(value); }

 private:
  template <class T>
  static T get(const std::map<std::string, T> &values, const char *key, T fallback) {
    const auto found = values.find(key);
    return found == values.end() ? fallback : found->second;
  }
};
