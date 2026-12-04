#include "auth.hpp"

#include <Preferences.h>

static String pin, token, agent;
static bool agentOn;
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
  p.end();
  if (!has || !validPin(pin) || token.length() != 32) save(DEFAULT_PIN, true);
  p.begin("auth", false);
  agent = p.getString("agent", "");
  agentOn = p.getBool("agentOn", false);
  p.end();
  if (agent.length() != 64) authAgentRegenerate();
}

static void saveAgent() {
  Preferences p;
  p.begin("auth", false);
  p.putString("agent", agent);
  p.putBool("agentOn", agentOn);
  p.end();
}

bool authAgentEnabled() { return agentOn; }
String authAgentToken() { return agent; }

void authAgentSet(bool on) {
  agentOn = on;
  saveAgent();
}

void authAgentRegenerate() {
  uint8_t raw[32];
  esp_fill_random(raw, sizeof raw);
  char buf[65];
  for (int i = 0; i < 32; i++) snprintf(buf + 2 * i, 3, "%02x", raw[i]);
  agent = buf;
  saveAgent();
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

bool authCheckToken(const String& candidate) { return equal(candidate, token); }

bool authCheckAgent(const String& bearer) { return agentOn && agent.length() == 64 && equal(bearer, agent); }
