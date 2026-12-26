#include <cassert>
#include <cstdio>
#include "version_logic.h"

int main() {
  Version v;
  assert(parseVersion("v1.2.3", v) && v.major == 1 && v.minor == 2 && v.patch == 3);
  assert(parseVersion("1.2.3", v));
  assert(!parseVersion("dev", v));
  assert(!parseVersion("1.2", v));
  assert(!parseVersion("v1.2.3-rc1", v));
  assert(!parseVersion("", v));

  assert(isNewer("v1.0.10", "1.0.9"));
  assert(isNewer("v2.0.0", "1.9.9"));
  assert(!isNewer("v1.0.0", "1.0.0"));
  assert(!isNewer("v0.9.0", "1.0.0"));
  assert(!isNewer("v1.0.1", "dev"));

  assert(updateAllowed("1.0.0", "v1.0.1", true, -1, "", 0));
  assert(updateAllowed("1.0.0", "v1.0.1", false, 40, "", 0));
  assert(!updateAllowed("1.0.0", "v1.0.1", false, 39, "", 0));
  assert(updateAllowed("1.0.0", "v1.0.1", true, 90, "v1.0.1", 1));
  assert(!updateAllowed("1.0.0", "v1.0.1", true, 90, "v1.0.1", 2));
  assert(updateAllowed("1.0.0", "v1.0.2", true, 90, "v1.0.1", 2));

  std::puts("version logic: all tests passed");
  return 0;
}
