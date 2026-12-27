#include "web_auth.h"

#include <Preferences.h>
#include <esp_system.h>
#include <mbedtls/md.h>
#include <mbedtls/pkcs5.h>

#include "settings_logic.h"

static const size_t SALT_SIZE = 16;
static const size_t HASH_SIZE = 32;
static const unsigned ITERATIONS = 10000;
static const unsigned long SESSION_IDLE_MS = 30UL * 60 * 1000;

static const unsigned long SETUP_CODE_MS = 10UL * 60 * 1000;

static char setupCode[7] = "";
static unsigned long setupCodeMadeAt = 0;
static char session[33] = "";
static unsigned long sessionSeen = 0;
static int failures = 0;
static unsigned long lockedAt = 0;
static unsigned long lockedMs = 0;

// The stored record is the salt followed by the hash, so both change together.
static bool readRecord(uint8_t *record) {
  Preferences prefs;
  if (!prefs.begin("auth", true)) return false;
  bool ok = prefs.getBytesLength("cred") == SALT_SIZE + HASH_SIZE &&
            prefs.getBytes("cred", record, SALT_SIZE + HASH_SIZE) == SALT_SIZE + HASH_SIZE;
  prefs.end();
  return ok;
}

static bool derive(const String &password, const uint8_t *salt, uint8_t *hash) {
  mbedtls_md_context_t md;
  mbedtls_md_init(&md);
  bool ok = mbedtls_md_setup(&md, mbedtls_md_info_from_type(MBEDTLS_MD_SHA256), 1) == 0 &&
            mbedtls_pkcs5_pbkdf2_hmac(&md, (const unsigned char *)password.c_str(), password.length(), salt,
                                      SALT_SIZE, ITERATIONS, HASH_SIZE, hash) == 0;
  mbedtls_md_free(&md);
  return ok;
}

static void countTry(bool ok) {
  if (ok) {
    failures = 0;
    lockedMs = 0;
    return;
  }
  failures++;
  lockedAt = millis();
  lockedMs = lockoutSeconds(failures) * 1000UL;
}

int authLockedFor() {
  if (lockedMs == 0) return 0;
  unsigned long passed = millis() - lockedAt;
  if (passed >= lockedMs) {
    lockedMs = 0;
    return 0;
  }
  return (lockedMs - passed + 999) / 1000;
}

bool authHasPassword() {
  uint8_t record[SALT_SIZE + HASH_SIZE];
  return readRecord(record);
}

bool authSetPassword(const String &password) {
  if (!passwordOk(password.c_str())) return false;
  uint8_t record[SALT_SIZE + HASH_SIZE];
  esp_fill_random(record, SALT_SIZE);
  if (!derive(password, record, record + SALT_SIZE)) return false;
  Preferences prefs;
  if (!prefs.begin("auth", false)) return false;
  bool ok = prefs.putBytes("cred", record, sizeof(record)) == sizeof(record);
  prefs.end();
  return ok;
}

bool authCheckPassword(const String &password) {
  if (authLockedFor() > 0) return false;
  uint8_t record[SALT_SIZE + HASH_SIZE];
  uint8_t hash[HASH_SIZE];
  bool ok = readRecord(record) && derive(password, record, hash) &&
            constantTimeEquals(hash, record + SALT_SIZE, HASH_SIZE);
  countTry(ok);
  return ok;
}

String authNewSetupCode() {
  snprintf(setupCode, sizeof(setupCode), "%06u", (unsigned)(esp_random() % 1000000));
  setupCodeMadeAt = millis();
  return setupCode;
}

bool authCheckSetupCode(const String &code) {
  if (authLockedFor() > 0) return false;
  if (millis() - setupCodeMadeAt >= SETUP_CODE_MS) setupCode[0] = '\0';
  bool ok = setupCode[0] != '\0' && code.length() == 6 && constantTimeEquals(code.c_str(), setupCode, 6);
  countTry(ok);
  if (ok) setupCode[0] = '\0';
  return ok;
}

String authStartSession() {
  uint8_t bytes[16];
  esp_fill_random(bytes, sizeof(bytes));
  for (int i = 0; i < 16; i++) sprintf(session + i * 2, "%02x", bytes[i]);
  sessionSeen = millis();
  return session;
}

bool authSessionValid(const String &token) {
  if (session[0] == '\0') return false;
  if (millis() - sessionSeen >= SESSION_IDLE_MS) {
    authEndSession();
    return false;
  }
  if (token.length() != 32 || !constantTimeEquals(token.c_str(), session, 32)) return false;
  sessionSeen = millis();
  return true;
}

void authEndSession() { session[0] = '\0'; }

bool authForget() {
  Preferences prefs;
  bool ok = prefs.begin("auth", false);
  if (ok) {
    ok = prefs.clear();
    prefs.end();
  }
  authEndSession();
  setupCode[0] = '\0';
  countTry(true);
  return ok;
}
