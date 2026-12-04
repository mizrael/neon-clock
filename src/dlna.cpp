#include "dlna.hpp"

#include <WiFi.h>
#include <WiFiUdp.h>

#include "app.hpp"
#include "audio.hpp"
#include "icon.hpp"

static const char* NAME = "Neon Clock";
static const IPAddress SSDP_ADDR(239, 255, 255, 250);
static const uint16_t SSDP_PORT = 1900;
static const uint32_t NOTIFY_MS = 30000;
static const char* AVT = "urn:schemas-upnp-org:service:AVTransport:1";
static const char* RC = "urn:schemas-upnp-org:service:RenderingControl:1";
static const char* CM = "urn:schemas-upnp-org:service:ConnectionManager:1";
static const char* DEVICE = "urn:schemas-upnp-org:device:MediaRenderer:1";
static const char* SINK =
    "http-get:*:audio/mpeg:*,http-get:*:audio/mp3:*,http-get:*:audio/aac:*,http-get:*:audio/flac:*,"
    "http-get:*:audio/x-flac:*,http-get:*:audio/wav:*,"
    "http-get:*:audio/x-wav:*,http-get:*:audio/ogg:*";

static WebServer* web;
static WiFiUDP udp;
static bool running;
static uint32_t lastNotify;
static String uuid, uri, title;

static String location() { return "http://" + WiFi.localIP().toString() + "/dlna/desc.xml"; }

static String unescape(String s) {
  s.replace("&lt;", "<");
  s.replace("&gt;", ">");
  s.replace("&quot;", "\"");
  s.replace("&apos;", "'");
  s.replace("&amp;", "&");
  return s;
}

static String escape(const String& in) {
  String s;
  for (char c : in) {
    if (c == '&') s += "&amp;";
    else if (c == '<') s += "&lt;";
    else if (c == '>') s += "&gt;";
    else if (c == '"') s += "&quot;";
    else s += c;
  }
  return s;
}

static String tag(const String& xml, const char* name) {
  String open = String("<") + name, close = String("</") + name + ">";
  int i = xml.indexOf(open);
  if (i < 0) return String();
  i = xml.indexOf('>', i);
  int j = xml.indexOf(close, i);
  if (i < 0 || j < 0) return String();
  return xml.substring(i + 1, j);
}

static String hms(uint32_t s) {
  char b[16];
  snprintf(b, sizeof b, "%lu:%02lu:%02lu", (unsigned long)(s / 3600), (unsigned long)(s / 60 % 60), (unsigned long)(s % 60));
  return b;
}

static CastState dlnaState() { return strcmp(appCastSource(), "DLNA") == 0 ? appCastState() : CastState::Stopped; }

static void ssdpSend(const IPAddress& ip, uint16_t port, const String& st, const char* nts) {
  String usn = st == uuid ? uuid : uuid + "::" + st;
  String msg = nts ? "NOTIFY * HTTP/1.1\r\nHOST: 239.255.255.250:1900\r\nNT: " + st + "\r\nNTS: " + nts + "\r\n"
                      : "HTTP/1.1 200 OK\r\nEXT:\r\nST: " + st + "\r\n";
  msg += "CACHE-CONTROL: max-age=1800\r\nLOCATION: " + location() + "\r\nSERVER: Arduino/1.0 UPnP/1.0 NeonClock/1.0\r\nUSN: " +
         usn + "\r\n\r\n";
  udp.beginPacket(ip, port);
  udp.print(msg);
  udp.endPacket();
}

static void notifyAll(const char* nts) {
  for (const String& st : {String("upnp:rootdevice"), uuid, String(DEVICE), String(AVT), String(RC), String(CM)})
    ssdpSend(SSDP_ADDR, SSDP_PORT, st, nts);
}

static String service(const char* type, const char* id, const char* name) {
  return String("<service><serviceType>") + type + "</serviceType><serviceId>urn:upnp-org:serviceId:" + id +
         "</serviceId><SCPDURL>/dlna/" + name + ".xml</SCPDURL><controlURL>/dlna/" + name + "</controlURL><eventSubURL>/dlna/" + name +
         "/event</eventSubURL></service>";
}

static void sendDesc() {
  String x = String("<?xml version=\"1.0\"?><root xmlns=\"urn:schemas-upnp-org:device-1-0\"><specVersion><major>1</major><minor>0</minor></specVersion><device><deviceType>") +
             DEVICE + "</deviceType><friendlyName>" + NAME +
             "</friendlyName><manufacturer>DIY</manufacturer><modelName>Neon Clock</modelName><modelNumber>1</modelNumber><UDN>" + uuid +
             "</UDN><dlna:X_DLNADOC xmlns:dlna=\"urn:schemas-dlna-org:device-1-0\">DMR-1.50</dlna:X_DLNADOC><presentationURL>http://" +
             WiFi.localIP().toString() + "/</presentationURL><iconList><icon><mimetype>image/png</mimetype><width>48</width><height>48</height>"
             "<depth>8</depth><url>/dlna/icon.png</url></icon></iconList><serviceList>" + service(AVT, "AVTransport", "avt") + service(RC, "RenderingControl", "rc") +
             service(CM, "ConnectionManager", "cm") + "</serviceList></device></root>";
  web->send(200, "text/xml; charset=\"utf-8\"", x);
}

static String arg(const char* name, const char* dir) {
  return String("<argument><name>") + name + "</name><direction>" + dir + "</direction><relatedStateVariable>A_ARG_TYPE_" + name +
         "</relatedStateVariable></argument>";
}

static String action(const char* name, std::initializer_list<const char*> in, std::initializer_list<const char*> out) {
  String a = String("<action><name>") + name + "</name><argumentList>";
  for (auto n : in) a += arg(n, "in");
  for (auto n : out) a += arg(n, "out");
  return a + "</argumentList></action>";
}

static void sendScpd(std::initializer_list<String> actions, std::initializer_list<const char*> vars) {
  String x = "<?xml version=\"1.0\"?><scpd xmlns=\"urn:schemas-upnp-org:service-1-0\"><specVersion><major>1</major><minor>0</minor></specVersion><actionList>";
  for (auto& a : actions) x += a;
  x += "</actionList><serviceStateTable>";
  for (auto v : vars) x += String("<stateVariable sendEvents=\"no\"><name>A_ARG_TYPE_") + v + "</name><dataType>string</dataType></stateVariable>";
  web->send(200, "text/xml; charset=\"utf-8\"", x + "</serviceStateTable></scpd>");
}

static void reply(const char* type, const String& act, const String& body) {
  web->send(200, "text/xml; charset=\"utf-8\"",
            "<?xml version=\"1.0\"?><s:Envelope xmlns:s=\"http://schemas.xmlsoap.org/soap/envelope/\" "
            "s:encodingStyle=\"http://schemas.xmlsoap.org/soap/encoding/\"><s:Body><u:" + act + "Response xmlns:u=\"" + type + "\">" +
                body + "</u:" + act + "Response></s:Body></s:Envelope>");
}

static void fault(int code, const char* text) {
  web->send(500, "text/xml; charset=\"utf-8\"",
            String("<?xml version=\"1.0\"?><s:Envelope xmlns:s=\"http://schemas.xmlsoap.org/soap/envelope/\" "
                   "s:encodingStyle=\"http://schemas.xmlsoap.org/soap/encoding/\"><s:Body><s:Fault><faultcode>s:Client</faultcode>"
                   "<faultstring>UPnPError</faultstring><detail><UPnPError xmlns=\"urn:schemas-upnp-org:control-1-0\"><errorCode>") +
                code + "</errorCode><errorDescription>" + text + "</errorDescription></UPnPError></detail></s:Fault></s:Body></s:Envelope>");
}

static String actionName() {
  String a = web->header("SOAPACTION");
  a.replace("\"", "");
  return a.substring(a.indexOf('#') + 1);
}

static const char* stateName() {
  switch (dlnaState()) {
    case CastState::Playing: return "PLAYING";
    case CastState::Paused: return "PAUSED_PLAYBACK";
    case CastState::Loading: return "TRANSITIONING";
    default: return "STOPPED";
  }
}

static void handleAvt() {
  String a = actionName(), body = web->arg("plain");
  if (a == "SetAVTransportURI") {
    uri = unescape(tag(body, "CurrentURI"));
    title = unescape(tag(unescape(tag(body, "CurrentURIMetaData")), "dc:title"));
    String artist = unescape(tag(unescape(tag(body, "CurrentURIMetaData")), "upnp:artist"));
    if (!artist.isEmpty()) title += " - " + artist;
    if (uri.length() >= 500) return fault(716, "URI too long");
    if (dlnaState() == CastState::Playing && !appCastPlay(uri.c_str(), title.c_str())) return fault(701, "Alarm ringing");
    return reply(AVT, a, "");
  }
  if (a == "Play") {
    if (dlnaState() == CastState::Paused) appCastPause(false);
    else if (uri.isEmpty() || !appCastPlay(uri.c_str(), title.c_str())) return fault(701, "Transition not available");
    return reply(AVT, a, "");
  }
  if (a == "Pause") {
    appCastPause(true);
    return reply(AVT, a, "");
  }
  if (a == "Stop") {
    appCastStop();
    return reply(AVT, a, "");
  }
  if (a == "GetTransportInfo")
    return reply(AVT, a, String("<CurrentTransportState>") + stateName() +
                             "</CurrentTransportState><CurrentTransportStatus>OK</CurrentTransportStatus><CurrentSpeed>1</CurrentSpeed>");
  if (a == "GetPositionInfo") {
    uint32_t pos, dur;
    audioPosition(pos, dur);
    bool on = dlnaState() != CastState::Stopped;
    return reply(AVT, a, String("<Track>") + (on ? 1 : 0) + "</Track><TrackDuration>" + hms(on ? dur : 0) + "</TrackDuration><TrackMetaData></TrackMetaData><TrackURI>" +
                             escape(uri) + "</TrackURI><RelTime>" + hms(on ? pos : 0) + "</RelTime><AbsTime>" + hms(on ? pos : 0) +
                             "</AbsTime><RelCount>2147483647</RelCount><AbsCount>2147483647</AbsCount>");
  }
  if (a == "GetMediaInfo")
    return reply(AVT, a, "<NrTracks>1</NrTracks><MediaDuration>0:00:00</MediaDuration><CurrentURI>" + escape(uri) +
                             "</CurrentURI><CurrentURIMetaData></CurrentURIMetaData><NextURI></NextURI><NextURIMetaData></NextURIMetaData>"
                             "<PlayMedium>NETWORK</PlayMedium><RecordMedium>NOT_IMPLEMENTED</RecordMedium><WriteStatus>NOT_IMPLEMENTED</WriteStatus>");
  if (a == "GetTransportSettings") return reply(AVT, a, "<PlayMode>NORMAL</PlayMode><RecQualityMode>NOT_IMPLEMENTED</RecQualityMode>");
  if (a == "GetCurrentTransportActions") return reply(AVT, a, "<Actions>Play,Pause,Stop</Actions>");
  fault(401, "Invalid Action");
}

static void handleRc() {
  String a = actionName(), body = web->arg("plain");
  if (a == "GetVolume") return reply(RC, a, String("<CurrentVolume>") + appConfig().volume * 10 + "</CurrentVolume>");
  if (a == "SetVolume") {
    long v = tag(body, "DesiredVolume").toInt();
    appSetVolume(constrain((v + 5) / 10, 1, VOLUME_MAX));
    return reply(RC, a, "");
  }
  if (a == "GetMute") return reply(RC, a, "<CurrentMute>0</CurrentMute>");
  if (a == "SetMute") {
    if (tag(body, "DesiredMute") == "1") appCastPause(true);
    return reply(RC, a, "");
  }
  fault(401, "Invalid Action");
}

static void handleCm() {
  String a = actionName();
  if (a == "GetProtocolInfo") return reply(CM, a, String("<Source></Source><Sink>") + SINK + "</Sink>");
  if (a == "GetCurrentConnectionIDs") return reply(CM, a, "<ConnectionIDs>0</ConnectionIDs>");
  if (a == "GetCurrentConnectionInfo")
    return reply(CM, a, "<RcsID>0</RcsID><AVTransportID>0</AVTransportID><ProtocolInfo></ProtocolInfo><PeerConnectionManager></PeerConnectionManager>"
                        "<PeerConnectionID>-1</PeerConnectionID><Direction>Input</Direction><Status>OK</Status>");
  fault(401, "Invalid Action");
}

static void on(WebServer& server, const char* path, HTTPMethod method, std::function<void()> fn) {
  server.on(path, method, [fn] {
    if (!running) return web->send(404, "text/plain", "Not found");
    fn();
  });
}

void dlnaRoutes(WebServer& server) {
  web = &server;
  on(server, "/dlna/desc.xml", HTTP_GET, sendDesc);
  on(server, "/dlna/icon.png", HTTP_GET, [] { web->send_P(200, "image/png", (const char*)ICON_PNG, sizeof ICON_PNG); });
  on(server, "/dlna/avt.xml", HTTP_GET, [] {
    sendScpd({action("SetAVTransportURI", {"InstanceID", "CurrentURI", "CurrentURIMetaData"}, {}), action("Play", {"InstanceID", "Speed"}, {}),
              action("Pause", {"InstanceID"}, {}), action("Stop", {"InstanceID"}, {}),
              action("GetTransportInfo", {"InstanceID"}, {"CurrentTransportState", "CurrentTransportStatus", "CurrentSpeed"}),
              action("GetPositionInfo", {"InstanceID"}, {"Track", "TrackDuration", "TrackMetaData", "TrackURI", "RelTime", "AbsTime", "RelCount", "AbsCount"}),
              action("GetMediaInfo", {"InstanceID"}, {"NrTracks", "MediaDuration", "CurrentURI", "CurrentURIMetaData", "NextURI", "NextURIMetaData", "PlayMedium", "RecordMedium", "WriteStatus"}),
              action("GetTransportSettings", {"InstanceID"}, {"PlayMode", "RecQualityMode"}),
              action("GetCurrentTransportActions", {"InstanceID"}, {"Actions"})},
             {"InstanceID", "CurrentURI", "CurrentURIMetaData", "Speed", "CurrentTransportState", "CurrentTransportStatus", "CurrentSpeed", "Track",
              "TrackDuration", "TrackMetaData", "TrackURI", "RelTime", "AbsTime", "RelCount", "AbsCount", "NrTracks", "MediaDuration", "NextURI",
              "NextURIMetaData", "PlayMedium", "RecordMedium", "WriteStatus", "PlayMode", "RecQualityMode", "Actions"});
  });
  on(server, "/dlna/rc.xml", HTTP_GET, [] {
    sendScpd({action("GetVolume", {"InstanceID", "Channel"}, {"CurrentVolume"}), action("SetVolume", {"InstanceID", "Channel", "DesiredVolume"}, {}),
              action("GetMute", {"InstanceID", "Channel"}, {"CurrentMute"}), action("SetMute", {"InstanceID", "Channel", "DesiredMute"}, {})},
             {"InstanceID", "Channel", "CurrentVolume", "DesiredVolume", "CurrentMute", "DesiredMute"});
  });
  on(server, "/dlna/cm.xml", HTTP_GET, [] {
    sendScpd({action("GetProtocolInfo", {}, {"Source", "Sink"}), action("GetCurrentConnectionIDs", {}, {"ConnectionIDs"}),
              action("GetCurrentConnectionInfo", {"ConnectionID"}, {"RcsID", "AVTransportID", "ProtocolInfo", "PeerConnectionManager", "PeerConnectionID", "Direction", "Status"})},
             {"Source", "Sink", "ConnectionIDs", "ConnectionID", "RcsID", "AVTransportID", "ProtocolInfo", "PeerConnectionManager", "PeerConnectionID", "Direction", "Status"});
  });
  on(server, "/dlna/avt", HTTP_POST, handleAvt);
  on(server, "/dlna/rc", HTTP_POST, handleRc);
  on(server, "/dlna/cm", HTTP_POST, handleCm);
}

void dlnaBegin() {
  if (running) return;
  uint8_t mac[6];
  WiFi.macAddress(mac);
  char id[64];
  snprintf(id, sizeof id, "uuid:4e656f6e-436c-6f63-6b00-%02x%02x%02x%02x%02x%02x", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
  uuid = id;
  running = udp.beginMulticast(SSDP_ADDR, SSDP_PORT);
  if (running) notifyAll("ssdp:alive");
  lastNotify = millis() - NOTIFY_MS + 3000;
  Serial.printf("DLNA %s as \"%s\"\n", running ? "started" : "failed", NAME);
}

void dlnaStop() {
  if (!running) return;
  notifyAll("ssdp:byebye");
  udp.stop();
  running = false;
}

void dlnaLoop() {
  if (!running) return;
  if (millis() - lastNotify >= NOTIFY_MS) {
    lastNotify = millis();
    notifyAll("ssdp:alive");
  }
  int n = udp.parsePacket();
  if (n <= 0) return;
  char buf[512];
  int len = udp.read(buf, sizeof buf - 1);
  buf[len > 0 ? len : 0] = 0;
  String req(buf);
  if (!req.startsWith("M-SEARCH")) return;
  int i = req.indexOf("\nST:");
  if (i < 0) i = req.indexOf("\nst:");
  if (i < 0) return;
  String st = req.substring(i + 4, req.indexOf('\r', i));
  st.trim();
  IPAddress ip = udp.remoteIP();
  uint16_t port = udp.remotePort();
  if (st == "ssdp:all") {
    for (const String& s : {String("upnp:rootdevice"), uuid, String(DEVICE), String(AVT), String(RC), String(CM)}) ssdpSend(ip, port, s, nullptr);
  } else if (st == "upnp:rootdevice" || st == uuid || st == DEVICE || st == AVT || st == RC || st == CM) {
    ssdpSend(ip, port, st, nullptr);
  }
}
