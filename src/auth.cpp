#include "auth.hpp"

#include <Preferences.h>

static String pin, token, agent;
static char pairingPin[7];
static uint32_t pairingStarted;
static uint8_t attempts;
static bool enabled = true;
static const char* DEFAULT_PIN = "0000";
static uint8_t failures;
static uint32_t lockStart;

static bool validPin(const String& p) {
  if (p.length() != 4) return false;
  for (char c : p)
    if (c < '0' || c > '9') return false;
  return true;
}

static void save(const String& newPin, bool on) {
  char buf[33];
  pin = newPin;
  enabled = on;
  for (int i = 0; i < 16; i++) snprintf(buf + 2 * i, 3, "%02x", (unsigned)(esp_random() & 0xFF));
  token = buf;
  Preferences p;
  p.begin("auth", false);
  p.putString("pin", pin);
  p.putString("token", token);
  p.putBool("on", enabled);
  p.end();
  failures = 0;
  lockStart = 0;
}

void authBegin() {
  Preferences p;
  p.begin("auth", false);
  bool has = p.isKey("pin") && p.isKey("token") && p.isKey("on");
  if (has) {
    pin = p.getString("pin");
    token = p.getString("token");
    enabled = p.getBool("on");
  }
  agent = p.getString("tlsAgent", "");
  p.end();
  if (!has || !validPin(pin) || token.length() != 32) save(DEFAULT_PIN, true);
}

bool authAgentEnabled() { return agent.length() == 64; }
String authAgentToken() { return agent; }

bool authAgentSet(bool on) {
  char buf[65] = "-";
  if (on) {
    for (int i = 0; i < 32; i++) snprintf(buf + 2 * i, 3, "%02x", (unsigned)(esp_random() & 255));
  }
  Preferences p;
  bool ok = p.begin("auth", false) && p.putString("tlsAgent", buf) == strlen(buf);
  p.end();
  if (ok) {
    agent = buf;
    ok = agent == buf;
  }
  pairingPin[0] = 0;
  return ok;
}

void authStartPairing() {
  snprintf(pairingPin, sizeof pairingPin, "%06u", (unsigned)(esp_random() % 1000000));
  pairingStarted = millis();
  attempts = 5;
}

const char* authPairingPin() { return pairingPin; }

bool authExpirePairing() {
  if (!pairingPin[0] || millis() - pairingStarted < 60000) return false;
  pairingPin[0] = 0;
  return true;
}

String authPin() { return pin; }
String authToken() { return token; }

bool authEnabled() { return enabled; }

void authReset() { save(DEFAULT_PIN, true); }

bool authSetPin(const String& newPin, bool on) {
  if (!validPin(newPin)) return false;
  save(newPin, on);
  return true;
}

static bool equal(const String& a, const String& b) {
  if (a.length() != b.length()) return false;
  uint8_t diff = 0;
  for (size_t i = 0; i < a.length(); i++) diff |= a[i] ^ b[i];
  return diff == 0;
}

bool authCheckPin(const String& candidate) {
  if (lockStart && millis() - lockStart < 60000) return false;
  lockStart = 0;
  if (equal(candidate, pin)) {
    failures = 0;
    return true;
  }
  if (++failures >= 5) {
    failures = 0;
    lockStart = millis() | 1;
  }
  return false;
}

bool authPairAgent(const String& candidate) {
  authExpirePairing();
  if (!pairingPin[0]) return false;
  bool ok = equal(candidate, pairingPin);
  if (--attempts == 0 || ok) pairingPin[0] = 0;
  return ok;
}

bool authCheckCookie(const String& header) {
  int i = 0;
  while (i < (int)header.length()) {
    while (header[i] == ' ') i++;
    int end = header.indexOf(';', i);
    if (end < 0) end = header.length();
    if (header.startsWith("t=", i)) return token.length() == 32 && equal(header.substring(i + 2, end), token);
    i = end + 1;
  }
  return false;
}

bool authCheckAgent(const String& bearer) { return authAgentEnabled() && equal(bearer, agent); }
