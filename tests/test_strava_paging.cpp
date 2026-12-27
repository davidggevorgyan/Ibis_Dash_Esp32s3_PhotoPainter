#include <cassert>
#include <cstdio>
#include <vector>
#include "strava_paging.h"

// Plays back one reply per request. A 200 reply carries `count` activities.
struct Reply {
  int code, count;
};

struct Run {
  bool complete;
  std::vector<int> requested;
  int used = 0, waits = 0;
};

static Run run(std::vector<Reply> replies, int maxPages = 100) {
  Run r;
  size_t next = 0;
  int count = 0;
  r.complete = readAllPages(
      3, maxPages,
      [&](int page) {
        r.requested.push_back(page);
        assert(next < replies.size());
        count = replies[next].count;
        return replies[next++].code;
      },
      [&]() {
        r.used += count;
        return count;
      },
      [&](int) { r.waits++; });
  assert(next == replies.size());
  return r;
}

int main() {
  Run r = run({{200, 100}, {200, 7}, {200, 0}});
  assert(r.complete && r.used == 107 && r.waits == 0);
  assert((r.requested == std::vector<int>{1, 2, 3}));

  // A page that fails is asked for again, and counted once.
  r = run({{200, 100}, {-1, 0}, {503, 0}, {200, 5}, {200, 0}});
  assert(r.complete && r.used == 105 && r.waits == 2);
  assert((r.requested == std::vector<int>{1, 2, 2, 2, 3}));

  // Three failures: the totals are incomplete.
  r = run({{200, 100}, {-1, 0}, {-1, 0}, {-1, 0}});
  assert(!r.complete && r.waits == 2);

  // A rejected request is not retried.
  r = run({{401, 0}});
  assert(!r.complete && r.waits == 0);
  r = run({{200, 100}, {429, 0}});
  assert(!r.complete && r.waits == 0);

  // The safety limit ends the fetch with what was read.
  r = run({{200, 100}, {200, 100}}, 2);
  assert(r.complete && r.used == 200);

  std::puts("strava paging: all tests passed");
  return 0;
}
