#include <cassert>
#include <cstdio>
#include "settings_logic.h"

int main() {
  assert(keepOrReplace("old", "") == "old");
  assert(keepOrReplace("old", "new") == "new");
  assert(keepOrReplace("", "") == "");

  assert(!passwordOk("1234567"));
  assert(passwordOk("12345678"));
  assert(!passwordOk(std::string(65, 'a')));

  assert(lockoutSeconds(0) == 0);
  assert(lockoutSeconds(2) == 0);
  assert(lockoutSeconds(3) == 5);
  assert(lockoutSeconds(4) == 10);
  assert(lockoutSeconds(100) == 300);

  assert(extractStravaCode("http://localhost/?state=&code=abc123&scope=read") == "abc123");
  assert(extractStravaCode("  abc123  ") == "abc123");
  assert(extractStravaCode("http://localhost/?error=access_denied") == "");
  assert(extractStravaCode("http://localhost/?code=ab%26cd") == "");
  assert(extractStravaCode("") == "");

  assert(validSport("Run") && validSport("Walk") && !validSport("run"));
  assert(validNumbers(1000, 12, 0));
  assert(!validNumbers(0, 12, 0));
  assert(!validNumbers(1000, 0, 0));
  assert(!validNumbers(1000, 169, 0));
  assert(!validNumbers(1000, 12, 3));
  puts("settings logic: OK");
}
