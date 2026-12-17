#include "wifi_setup.hpp"

#include <DNSServer.h>
#include <Preferences.h>
#include <WebServer.h>
#include <WiFi.h>

#include "app.hpp"
#include "config.h"
#include "touch.hpp"
#include "ui.hpp"

static const uint32_t CONNECT_TIMEOUT_MS = 20000;

bool loadCreds(String& ssid, String& pass) {
  Preferences prefs;
  prefs.begin("wifi", false);
  bool has = prefs.isKey("ssid") && prefs.isKey("pass");
  ssid = has ? prefs.getString("ssid") : String();
  pass = has ? prefs.getString("pass") : String();
  prefs.end();
  return ssid.length() > 0;
}

static void saveCreds(const String& ssid, const String& pass) {
  Preferences prefs;
  prefs.begin("wifi", false);
  prefs.putString("ssid", ssid);
  prefs.putString("pass", pass);
  prefs.end();
}

bool connectWifi(const String& ssid, const String& pass) {
  WiFi.mode(WIFI_STA);
  WiFi.setHostname(appConfig().name);
  WiFi.begin(ssid.c_str(), pass.c_str());
  bool ok = WiFi.waitForConnectResult(CONNECT_TIMEOUT_MS) == WL_CONNECTED;
  if (ok) WiFi.enableIPv6();
  Serial.printf("WiFi %s: %s\n", ssid.c_str(), ok ? WiFi.localIP().toString().c_str() : "failed");
  if (!ok) WiFi.disconnect(true);
  return ok;
}

static String randomPassword() {
  static const char chars[] = "abcdefghjkmnpqrstuvwxyz23456789";
  String p;
  for (int i = 0; i < 12; i++) p += chars[esp_random() % (sizeof chars - 1)];
  return p;
}

static String htmlEscape(const String& s) {
  String out;
  for (char c : s) {
    switch (c) {
      case '&': out += "&amp;"; break;
      case '<': out += "&lt;"; break;
      case '>': out += "&gt;"; break;
      case '"': out += "&quot;"; break;
      case '\'': out += "&#39;"; break;
      default: out += c;
    }
  }
  return out;
}

static String scanOptions() {
  int n = WiFi.scanNetworks();
  String opts;
  for (int i = 0; i < n; i++) {
    String s = WiFi.SSID(i);
    if (s.isEmpty()) continue;
    String e = htmlEscape(s);
    if (opts.indexOf("\"" + e + "\"") >= 0) continue;
    opts += "<option value=\"" + e + "\">" + e + "</option>";
  }
  WiFi.scanDelete();
  return opts;
}

static String page(const String& options) {
  return "<!doctype html><meta name=viewport content='width=device-width,initial-scale=1'>"
         "<title>Clock</title><style>body{font:18px sans-serif;margin:2em}select,input,button{font:inherit;"
         "width:100%;padding:.6em;margin:.4em 0;box-sizing:border-box}</style>"
         "<form method=post action=/save><select name=s>" +
         options +
         "</select><input name=p type=password placeholder=Password autocomplete=off>"
         "<button>Connect</button></form>";
}

static void drawSetupScreen(LGFX& lcd, const String& qr, const ui::Button* cancel) {
  lcd.fillScreen(TFT_BLACK);
  int size = layout::S(layout::H - 20);
  lcd.qrcode(qr.c_str(), layout::X(10), layout::S(10), size, 1, true);
  ui::wifiIcon(lcd, layout::X(280), layout::S(60), TFT_CYAN);
  if (cancel) cancel->draw(lcd);
}

SetupResult runSetup(LGFX& lcd, bool cancellable) {
  WiFi.disconnect(true);
  WiFi.mode(WIFI_AP_STA);
  String options = scanOptions();
  String apPass = randomPassword();
  String apSsid = "Clock-Setup-" + macSuffix();
  WiFi.softAP(apSsid.c_str(), apPass.c_str());
  IPAddress ip = WiFi.softAPIP();
  Serial.printf("Setup AP %s at %s\n", apSsid.c_str(), ip.toString().c_str());

  DNSServer dns;
  dns.start(53, "*", ip);
  WebServer server(80);
  String newSsid, newPass;
  uint32_t submittedAt = 0;
  String home = "http://" + ip.toString() + "/";

  server.on("/", HTTP_GET, [&] {
    if (options.isEmpty()) options = scanOptions();
    server.send(200, "text/html", page(options));
  });
  server.on("/save", HTTP_POST, [&] {
    newSsid = server.arg("s");
    newPass = server.arg("p");
    if (newSsid.length() > 0) submittedAt = millis();
    server.send(200, "text/html",
                "<meta name=viewport content='width=device-width'><p style='font:18px sans-serif;margin:2em'>"
                "Connecting. Check the clock.</p>");
  });
  server.onNotFound([&] {
    server.sendHeader("Location", home);
    server.send(302, "text/plain", "");
  });
  server.begin();

  ui::Button cancel{layout::W - 70, layout::H - 70, 60, 60, ui::backIcon, TFT_WHITE};
  drawSetupScreen(lcd, "WIFI:T:WPA;S:" + apSsid + ";P:" + apPass + ";;", cancellable ? &cancel : nullptr);

  bool cancelled = false;
  while (!cancelled && !(submittedAt && millis() - submittedAt > 1500)) {
    dns.processNextRequest();
    server.handleClient();
    int tx, ty;
    if (cancellable && touchTap(lcd, tx, ty) && cancel.hit(tx, ty)) cancelled = true;
    delay(5);
  }

  server.stop();
  dns.stop();
  WiFi.softAPdisconnect(true);
  if (cancelled) return SetupResult::Cancelled;

  ui::connecting(lcd);
  if (!connectWifi(newSsid, newPass)) return SetupResult::Failed;
  saveCreds(newSsid, newPass);
  return SetupResult::Connected;
}
