#pragma once

// readPage(page) returns 200, an HTTP error, or -1. usePage() takes the page just
// read and returns how many activities it had. False means pages are missing.
template <typename ReadPage, typename UsePage, typename Wait>
bool readAllPages(int attempts, int maxPages, ReadPage readPage, UsePage usePage, Wait beforeRetry) {
  for (int page = 1; page <= maxPages; page++) {
    int code = -1;
    for (int attempt = 1; attempt <= attempts; attempt++) {
      if (attempt > 1) beforeRetry(attempt);
      code = readPage(page);
      // A rejected request (bad token, rate limit) will not improve by retrying.
      if (code == 200 || (code >= 400 && code < 500)) break;
    }
    if (code != 200) return false;
    if (usePage() == 0) return true;
  }
  return true;  // safety limit
}
