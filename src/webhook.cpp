#include "webhook.hpp"

#include <HTTPClient.h>
#include <Preferences.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <time.h>

#include "app.hpp"
#include "weather.hpp"

extern const uint8_t CA_BUNDLE[] asm("_binary_certs_x509_crt_bundle_start");

struct Event {
  char name[16];
  char detail[64];
  time_t at;
};

static const size_t URL_MAX = 200, HEAP_FLOOR = 60000;
static const time_t STALE_S = 60;
static QueueHandle_t queue;
static String url;
static bool on;
static volatile bool busy;

void hookBegin() {
  Preferences p;
  p.begin("hook", true);
  url = p.getString("url", "");
  on = p.getBool("on", false);
  p.end();
  if (!queue) queue = xQueueCreate(6, sizeof(Event));
}

String hookUrl() { return url; }
bool hookOn() { return on; }
bool hookBusy() { return busy; }

bool hookSet(const String& u, bool enable) {
  if (!u.isEmpty() && !(u.startsWith("http://") || u.startsWith("https://"))) return false;
  if (u.length() > URL_MAX) return false;
  for (size_t i = 0; i < u.length(); i++)
    if ((uint8_t)u[i] <= 0x20 || (uint8_t)u[i] >= 0x7F) return false;
  url = u;
  on = enable && !u.isEmpty();
  Preferences p;
  p.begin("hook", false);
  p.putString("url", url);
  p.putBool("on", on);
  p.end();
  return true;
}

void hookEvent(const char* event, const String& detail) {
  if (!on || !queue) return;
  Event e = {};
  strlcpy(e.name, event, sizeof e.name);
  strlcpy(e.detail, detail.c_str(), sizeof e.detail);
  e.at = time(nullptr);
  xQueueSend(queue, &e, 0);
}

static String body(const Event& e) {
  char t[32];
  struct tm tm;
  localtime_r(&e.at, &tm);
  strftime(t, sizeof t, "%Y-%m-%dT%H:%M:%S%z", &tm);
  String d;
  for (const char* p = e.detail; *p; p++) {
    if (*p == '"' || *p == '\\') d += '\\';
    if ((uint8_t)*p >= 0x20) d += *p;
  }
  return String("{\"event\":\"") + e.name + "\",\"device\":\"" + appConfig().name + "\",\"time\":\"" + t + "\",\"detail\":\"" + d + "\"}";
}

static void post(const String& target, const Event& e) {
  WiFiClientSecure tls;
  WiFiClient plain;
  bool secure = target.startsWith("https://");
  if (secure) {
    tls.setCACertBundle(CA_BUNDLE);
    tls.setHandshakeTimeout(5);
  }
  HTTPClient http;
  http.setConnectTimeout(4000);
  http.setTimeout(4000);
  if (!(secure ? http.begin(tls, target) : http.begin(plain, target))) return;
  String title = displayName(appConfig().name) + ": " + e.name;
  title.replace('_', ' ');
  http.addHeader("Content-Type", "application/json");
  http.addHeader("Title", title);
  http.addHeader("Tags", "alarm_clock");
  http.POST(body(e));
  http.end();
}

static void task(void*) {
  Event e;
  String target = url;
  while (heap_caps_get_free_size(MALLOC_CAP_INTERNAL) > HEAP_FLOOR && xQueueReceive(queue, &e, 0) == pdTRUE)
    if (time(nullptr) - e.at < STALE_S) post(target, e);
  busy = false;
  vTaskDelete(nullptr);
}

void hookLoop(bool allowed) {
  if (busy || !queue || !uxQueueMessagesWaiting(queue)) return;
  if (!on || WiFi.status() != WL_CONNECTED) return (void)xQueueReset(queue);
  if (!allowed || weatherBusy() || heap_caps_get_free_size(MALLOC_CAP_INTERNAL) <= HEAP_FLOOR) return;
  busy = true;
  if (xTaskCreatePinnedToCore(task, "hook", 10240, nullptr, 1, nullptr, 0) != pdPASS) busy = false;
}
