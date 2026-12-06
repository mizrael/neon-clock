#include "mcp.hpp"

#include <ArduinoJson.h>
#include <WiFi.h>
#include <time.h>

#include "alarm.hpp"
#include "app.hpp"
#include "auth.hpp"
#include "weather.hpp"
#include "web.hpp"

static WebServer* web;

static const char TOOLS[] PROGMEM = R"JSON([
{"name":"get_status","description":"Current clock state: local time, whether an alarm or timer is ringing, timer, what is playing, volume, next alarm and weather.","inputSchema":{"type":"object","properties":{}}},
{"name":"set_timer","description":"Start the kitchen countdown timer (replaces a running one). Give minutes, seconds, or both; total must be 10 s to 99 min 59 s.","inputSchema":{"type":"object","properties":{"minutes":{"type":"integer","minimum":0,"maximum":99},"seconds":{"type":"integer","minimum":0,"maximum":5999}}}},
{"name":"pause_timer","description":"Pause the running timer, or resume it with resume=true.","inputSchema":{"type":"object","properties":{"resume":{"type":"boolean","default":false}}}},
{"name":"cancel_timer","description":"Cancel the timer. To silence a timer that is ringing use stop_alarm.","inputSchema":{"type":"object","properties":{}}},
{"name":"list_stations","description":"List the saved internet radio stations with their index.","inputSchema":{"type":"object","properties":{}}},
{"name":"play_radio","description":"Play a saved radio station, matched by index or fuzzy name (case-insensitive, partial words ok). Without a station, resumes the last one.","inputSchema":{"type":"object","properties":{"station":{"type":"string","description":"Station name, part of it, or its index"}}}},
{"name":"stop_audio","description":"Stop the radio, a URL or a DLNA cast.","inputSchema":{"type":"object","properties":{}}},
{"name":"set_volume","description":"Set the speaker volume used by radio, alarms and timer (1 quietest, 10 loudest). Use stop_audio for silence.","inputSchema":{"type":"object","properties":{"level":{"type":"integer","minimum":1,"maximum":10}},"required":["level"]}},
{"name":"list_alarms","description":"List alarms with their index, time, days, enabled flag, sound and gentle wake-up.","inputSchema":{"type":"object","properties":{}}},
{"name":"set_alarm","description":"Create an alarm, or update the alarm at index. The alarm is enabled. Days: 'daily', 'weekdays', 'weekends', 'once', or a comma list like 'mon,wed,fri'. Sound: Beep, Chime, Rising, Custom or a station name. Gentle fades volume in over 60 s.","inputSchema":{"type":"object","properties":{"time":{"type":"string","description":"24-hour HH:MM"},"days":{"type":"string","default":"daily"},"sound":{"type":"string","default":"Beep"},"gentle":{"type":"boolean","default":true},"index":{"type":"integer","minimum":0,"description":"Existing alarm to update; omit to create"}},"required":["time"]}},
{"name":"enable_alarm","description":"Turn an alarm on or off without deleting it.","inputSchema":{"type":"object","properties":{"index":{"type":"integer","minimum":0},"enabled":{"type":"boolean","default":true}},"required":["index"]}},
{"name":"delete_alarm","description":"Delete the alarm at index.","inputSchema":{"type":"object","properties":{"index":{"type":"integer","minimum":0}},"required":["index"]}},
{"name":"snooze","description":"Snooze the ringing alarm for 9 minutes.","inputSchema":{"type":"object","properties":{}}},
{"name":"stop_alarm","description":"Stop the ringing alarm or the ringing timer.","inputSchema":{"type":"object","properties":{}}},
{"name":"play_url","description":"Play an http(s) audio stream or file (MP3, AAC, WAV, FLAC) on the clock. Stops the radio. Refused while an alarm or timer rings.","inputSchema":{"type":"object","properties":{"url":{"type":"string"},"title":{"type":"string"}},"required":["url"]}},
{"name":"reboot","description":"Restart the clock (takes about 20 s). Settings and alarms are kept; a running timer is lost.","inputSchema":{"type":"object","properties":{}}},
{"name":"get_weather","description":"Current weather at the configured place: temperature, today's high and low, conditions, units and age of the data.","inputSchema":{"type":"object","properties":{}}}
])JSON";

static const char* const DAY_NAMES[] = {"mon", "tue", "wed", "thu", "fri", "sat", "sun"};
static const char* const TIMER_STATES[] = {"off", "running", "paused", "ringing"};
static const char* const CAST_STATES[] = {"stopped", "loading", "playing", "paused"};

static const char* weatherText(int code) {
  if (code <= 1) return "clear";
  if (code == 2) return "partly cloudy";
  if (code == 3) return "overcast";
  if (code < 50) return "fog";
  if (code < 70 || (code >= 80 && code <= 82)) return "rain";
  if (code < 87) return "snow";
  return "thunderstorm";
}

static String lower(String s) {
  s.toLowerCase();
  return s;
}

static String daysText(uint8_t days) {
  if (!days) return "once";
  if (days == ALL_DAYS) return "daily";
  if (days == 0x1F) return "weekdays";
  if (days == 0x60) return "weekends";
  String s;
  for (int i = 0; i < 7; i++)
    if (days & (1 << i)) s += String(s.isEmpty() ? "" : ",") + DAY_NAMES[i];
  return s;
}

static bool parseDays(String s, uint8_t& days) {
  s = lower(s);
  s.trim();
  if (s == "" || s == "daily" || s == "every day" || s == "everyday") return days = ALL_DAYS, true;
  if (s == "weekdays") return days = 0x1F, true;
  if (s == "weekends") return days = 0x60, true;
  if (s == "once" || s == "none") return days = 0, true;
  days = 0;
  while (s.length()) {
    int c = s.indexOf(',');
    String d = c < 0 ? s : s.substring(0, c);
    s = c < 0 ? "" : s.substring(c + 1);
    d.trim();
    int i = 0;
    while (i < 7 && !d.startsWith(DAY_NAMES[i])) i++;
    if (i == 7 || d.length() < 3) return false;
    days |= 1 << i;
  }
  return true;
}

static bool parseSound(const String& name, int8_t& sound) {
  String n = lower(name);
  for (int i = -4; i < appStations().count; i++)
    if (lower(appSoundName(i)) == n) return sound = i, true;
  return false;
}

static int findStation(const String& query) {
  const StationList& st = appStations();
  String q = lower(query);
  q.trim();
  char* end;
  long n = strtol(q.c_str(), &end, 10);
  if (!q.isEmpty() && *end == 0) return n >= 0 && n < st.count ? n : -1;
  int best = -1, bestScore = 0;
  for (int i = 0; i < st.count; i++) {
    String name = lower(st.items[i].name);
    int score = name == q ? 1000 : name.indexOf(q) >= 0 ? 500 + q.length() : 0;
    if (!score) {
      String rest = q;
      int total = 0, hit = 0;
      while (rest.length()) {
        int sp = rest.indexOf(' ');
        String w = sp < 0 ? rest : rest.substring(0, sp);
        rest = sp < 0 ? "" : rest.substring(sp + 1);
        total += w.length();
        if (w.length() >= 2 && name.indexOf(w) >= 0) hit += w.length();
      }
      if (hit * 2 >= total) score = 10 * hit;
    }
    if (score > bestScore) best = i, bestScore = score;
  }
  return best;
}

static void alarmJson(JsonObject o, int i) {
  const AlarmEntry& a = appAlarms().items[i];
  char t[6];
  snprintf(t, sizeof t, "%02u:%02u", a.hour, a.minute);
  o["index"] = i;
  o["time"] = t;
  o["days"] = daysText(a.days);
  o["enabled"] = a.on;
  o["sound"] = appSoundName(a.sound);
  o["gentle"] = a.gentle;
}

static void weatherJson(JsonObject o) {
  const Config& c = appConfig();
  const Weather& w = weatherNow();
  o["place"] = c.place;
  if (!w.valid) return;
  auto unit = [&](float v) { return roundf(c.fahrenheit ? v * 9 / 5 + 32 : v); };
  o["units"] = c.fahrenheit ? "F" : "C";
  o["temperature"] = unit(w.temp);
  o["high"] = unit(w.hi);
  o["low"] = unit(w.lo);
  o["conditions"] = weatherText(w.code);
  o["age_minutes"] = (millis() - w.at) / 60000;
}

static String toolStatus() {
  JsonDocument d;
  time_t now = time(nullptr);
  struct tm t;
  localtime_r(&now, &t);
  char buf[32];
  strftime(buf, sizeof buf, "%Y-%m-%d %H:%M %a", &t);
  d["local_time"] = buf;
  uint8_t ts = appTimerState();
  d["ringing"] = appRinging() ? "alarm" : ts == 3 ? "timer" : "none";
  JsonObject timer = d["timer"].to<JsonObject>();
  timer["state"] = TIMER_STATES[ts < 4 ? ts : 0];
  if (ts == 1 || ts == 2) timer["seconds_left"] = appTimerLeft();
  JsonObject audio = d["audio"].to<JsonObject>();
  const Config& c = appConfig();
  if (appCastState() != CastState::Stopped) {
    audio["source"] = appCastSource();
    audio["state"] = CAST_STATES[(int)appCastState()];
    audio["title"] = appCastTitle();
  } else if (appRadioOn() && c.radioIndex < appStations().count) {
    audio["source"] = "radio";
    audio["station"] = appStations().items[c.radioIndex].name;
  } else {
    audio["source"] = "none";
  }
  d["volume"] = c.volume;
  d["brightness"] = c.brightness;
  time_t at;
  if (nextAlarm(appAlarms(), now, at)) {
    localtime_r(&at, &t);
    strftime(buf, sizeof buf, "%a %H:%M", &t);
    d["next_alarm"] = buf;
  }
  weatherJson(d["weather"].to<JsonObject>());
  String out;
  serializeJson(d, out);
  return out;
}

static bool call(const String& name, JsonObjectConst a, String& text) {
  if (name == "get_status") return text = toolStatus(), true;
  if (name == "get_weather") {
    JsonDocument d;
    weatherJson(d.to<JsonObject>());
    if (!weatherNow().valid) d["note"] = appConfig().place[0] ? "no data yet" : "no place set; set one in web Settings";
    serializeJson(d, text);
    return true;
  }
  if (name == "set_timer") {
    long s = (a["minutes"] | 0L) * 60 + (a["seconds"] | 0L);
    if (s < 10 || s > 5999) return text = "Duration must be 10 s to 99:59", false;
    if (!appTimer("start", s)) return text = "Timer is ringing; stop it first", false;
    return text = "Timer started for " + String(s / 60) + " min " + String(s % 60) + " s", true;
  }
  if (name == "pause_timer") {
    bool resume = a["resume"] | false;
    uint8_t want = resume ? 2 : 1;
    if (appTimerState() != want) return text = resume ? "Timer is not paused" : "Timer is not running", false;
    appTimer(resume ? "resume" : "pause", 0);
    return text = resume ? "Timer resumed" : "Timer paused", true;
  }
  if (name == "cancel_timer") {
    if (appTimerState() == 0) return text = "No timer", true;
    if (!appTimer("cancel", 0)) return text = "Timer is ringing; use stop_alarm", false;
    return text = "Timer cancelled", true;
  }
  if (name == "list_stations") {
    JsonDocument d;
    for (int i = 0; i < appStations().count; i++) {
      JsonObject o = d.add<JsonObject>();
      o["index"] = i;
      o["name"] = appStations().items[i].name;
    }
    serializeJson(d, text);
    return true;
  }
  if (name == "play_radio") {
    if (appRinging() || appTimerState() == 3) return text = "Alarm or timer is ringing", false;
    if (appStations().count == 0) return text = "No stations saved", false;
    String q = a["station"] | "";
    int i = q.isEmpty() ? appConfig().radioIndex : findStation(q);
    if (i < 0 || i >= appStations().count) return text = "No station matches '" + q + "'. Use list_stations.", false;
    appRadioSelect(i);
    return text = String("Playing ") + appStations().items[i].name, true;
  }
  if (name == "stop_audio") {
    appRadioPlay(false);
    return text = "Audio stopped", true;
  }
  if (name == "set_volume") {
    long v = a["level"] | -1L;
    if (v < 1 || v > VOLUME_MAX) return text = "level must be 1-10", false;
    appSetVolume(v);
    return text = "Volume " + String(v), true;
  }
  if (name == "list_alarms") {
    JsonDocument d;
    d.to<JsonArray>();
    for (int i = 0; i < appAlarms().count; i++) alarmJson(d.add<JsonObject>(), i);
    serializeJson(d, text);
    return true;
  }
  if (name == "set_alarm") {
    String tm = a["time"] | "";
    int c = tm.indexOf(':');
    long h = c > 0 ? tm.substring(0, c).toInt() : -1, m = c > 0 ? tm.substring(c + 1).toInt() : -1;
    if (c < 1 || tm.length() - c != 3 || h < 0 || h > 23 || m < 0 || m > 59) return text = "time must be HH:MM (24-hour)", false;
    long index = a["index"] | -1L;
    if (index >= appAlarms().count) return text = "No alarm at that index", false;
    AlarmEntry e = index >= 0 ? appAlarms().items[index] : AlarmEntry();
    e.hour = h;
    e.minute = m;
    e.on = true;
    if (!a["days"].isNull() || index < 0) {
      uint8_t days;
      if (!parseDays(a["days"] | "daily", days)) return text = "days must be daily, weekdays, weekends, once or e.g. mon,wed,fri", false;
      e.days = days;
    }
    if (!a["sound"].isNull()) {
      int8_t s;
      if (!parseSound(a["sound"] | "", s)) return text = "Unknown sound; use Beep, Chime, Rising, Custom or a station name", false;
      e.sound = s;
    }
    if (!a["gentle"].isNull()) e.gentle = a["gentle"];
    if (!appSaveAlarm(index, e)) return text = "Max 6 alarms", false;
    int i = index >= 0 ? index : appAlarms().count - 1;
    JsonDocument d;
    alarmJson(d.to<JsonObject>(), i);
    serializeJson(d, text);
    return true;
  }
  if (name == "enable_alarm" || name == "delete_alarm") {
    long i = a["index"] | -1L;
    if (i < 0 || i >= appAlarms().count) return text = "No alarm at that index; use list_alarms", false;
    if (name == "delete_alarm") return appDeleteAlarm(i), text = "Alarm deleted", true;
    AlarmEntry e = appAlarms().items[i];
    e.on = a["enabled"] | true;
    appSaveAlarm(i, e);
    return text = e.on ? "Alarm enabled" : "Alarm disabled", true;
  }
  if (name == "snooze") {
    if (!appRinging()) return text = "No alarm is ringing", false;
    appRing(true);
    return text = "Snoozed for 9 minutes", true;
  }
  if (name == "stop_alarm") {
    if (appRinging()) return appRing(false), text = "Alarm stopped", true;
    if (appTimerState() == 3) return appTimer("stop", 0), text = "Timer stopped", true;
    return text = "Nothing is ringing", false;
  }
  if (name == "reboot") {
    if (!appReboot(500)) return text = "Update in progress", false;
    return text = "Restarting in a moment; back in about 20 s", true;
  }
  if (name == "play_url") {
    String url = a["url"] | "", title = a["title"] | "";
    if (!webValidStreamUrl(url)) return text = "url must be http(s), printable, 12-400 chars", false;
    if (title.isEmpty()) title = url.substring(url.lastIndexOf('/') + 1);
    if (!appCastPlay(url.c_str(), title.substring(0, 64).c_str(), false)) return text = "Alarm or timer is ringing", false;
    return text = "Playing " + url, true;
  }
  return text = "Unknown tool: " + name, false;
}

static void reply(JsonVariantConst id, const String& result) {
  String ids;
  serializeJson(id, ids);
  String out = "{\"jsonrpc\":\"2.0\",\"id\":" + ids + ",\"result\":" + result + "}";
  web->send(200, "application/json", out);
}

static void error(JsonVariantConst id, int code, const char* message) {
  JsonDocument d;
  d["jsonrpc"] = "2.0";
  d["id"] = id;
  d["error"]["code"] = code;
  d["error"]["message"] = message;
  String out;
  serializeJson(d, out);
  web->send(200, "application/json", out);
}

static bool allowedOrigin() {
  String o = web->header("Origin");
  if (o.isEmpty()) return true;
  String host = o.substring(o.indexOf("://") + 3);
  int c = host.indexOf(':');
  if (c >= 0) host = host.substring(0, c);
  return host == String(appConfig().name) + ".local" || host == WiFi.localIP().toString() || host == "localhost" || host == "127.0.0.1";
}

static void handle() {
  if (!allowedOrigin()) return web->send(403, "text/plain", "Origin not allowed");
  String auth = web->header("Authorization");
  if (!auth.startsWith("Bearer ") || !authCheckAgent(auth.substring(7))) {
    web->sendHeader("WWW-Authenticate", "Bearer");
    return web->send(401, "text/plain", authAgentEnabled() ? "Bad token" : "Agent access is off; enable it in web Settings");
  }
  JsonDocument req;
  if (deserializeJson(req, web->arg("plain")) || !req.is<JsonObject>()) return error(JsonVariantConst(), -32700, "Parse error");
  JsonVariantConst id = req["id"];
  String method = req["method"] | "";
  if (id.isNull()) return web->send(202, "text/plain", "");
  if (method == "initialize") {
    String v = req["params"]["protocolVersion"] | "";
    if (v != "2025-06-18" && v != "2025-03-26" && v != "2024-11-05") v = "2025-06-18";
    return reply(id, "{\"protocolVersion\":\"" + v +
                         "\",\"capabilities\":{\"tools\":{\"listChanged\":false}},\"serverInfo\":{\"name\":\"" + String(appConfig().name) + "\",\"version\":\"1.0\"},"
                         "\"instructions\":\"Controls a bedside alarm clock with radio, kitchen timer and weather. Call get_status first.\"}");
  }
  if (method == "ping") return reply(id, "{}");
  if (method == "tools/list") return reply(id, String("{\"tools\":") + FPSTR(TOOLS) + "}");
  if (method == "tools/call") {
    String name = req["params"]["name"] | "";
    String text;
    bool ok = call(name, req["params"]["arguments"].as<JsonObjectConst>(), text);
    JsonDocument r;
    r["content"][0]["type"] = "text";
    r["content"][0]["text"] = text;
    r["isError"] = !ok;
    String out;
    serializeJson(r, out);
    return reply(id, out);
  }
  error(id, -32601, "Method not found");
}

void mcpRoutes(WebServer& server) {
  web = &server;
  server.on("/mcp", HTTP_POST, handle);
  server.on("/mcp", HTTP_GET, [] { web->send(405, "text/plain", "POST only"); });
  server.on("/mcp", HTTP_DELETE, [] { web->send(405, "text/plain", "No sessions"); });
}
