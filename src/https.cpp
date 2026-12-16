#include "https.hpp"

#include <Arduino.h>
#include <atomic>
#include <esp_http_server.h>
#include <esp_tls.h>
#include <fcntl.h>
#include <freertos/semphr.h>
#include <mbedtls/ssl_ciphersuites.h>
#include <mutex>
#include <unistd.h>

#include "app.hpp"
#include "auth.hpp"
#include "mcp.hpp"
#include "tls.hpp"

enum class Route : uint8_t { Mcp, AgentPage, AgentReveal };
enum class State : uint8_t { Idle, Pending, Running, Done, Abandoned };

struct Job {
  Route route;
  String body, authorization, origin;
  McpReply reply;
  uint32_t queued;
};

static const size_t BODY_MAX = 4096, HEADER_MAX = 128;
static const uint32_t WAIT_MS = 5000;
static const int CIPHERS[] = {MBEDTLS_TLS_ECDHE_ECDSA_WITH_AES_128_GCM_SHA256, MBEDTLS_TLS_ECDHE_ECDSA_WITH_AES_256_GCM_SHA384, 0};

static httpd_handle_t server;
static std::atomic<bool> stopping{true};
static std::mutex lock;
static SemaphoreHandle_t done;
static Job job;
static State state = State::Idle;

static esp_tls_t* session;
static uint32_t ioStarted;
static bool receiving;

template <typename Operation>
static int transfer(uint32_t started, uint32_t timeout, Operation op) {
  while (!stopping && millis() - started < timeout) {
    int n = op();
    if (n != ESP_TLS_ERR_SSL_WANT_READ && n != ESP_TLS_ERR_SSL_WANT_WRITE) return n;
    vTaskDelay(1);
  }
  return HTTPD_SOCK_ERR_FAIL;
}

static int receive(httpd_handle_t, int, char* data, size_t len, int) {
  if (!receiving) ioStarted = millis();
  receiving = true;
  return transfer(ioStarted, WAIT_MS, [&] { return esp_tls_conn_read(session, data, len); });
}

static int sendData(httpd_handle_t, int, const char* data, size_t len, int) {
  if (receiving) ioStarted = millis();
  receiving = false;
  return transfer(ioStarted, WAIT_MS, [&] { return esp_tls_conn_write(session, data, len); });
}

static void releaseSession(void* ctx) {
  esp_tls_server_session_delete(static_cast<esp_tls_t*>(ctx));
  session = nullptr;
}

static esp_err_t handshake(httpd_handle_t hd, int fd) {
  size_t before = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
  uint32_t started = millis();
  static esp_key_config_t key{};
  key.source = ESP_KEY_SOURCE_PSA;
  key.psa.key_id = tlsKey();
  static esp_tls_cfg_server_t cfg{};
  size_t len;
  cfg.servercert_buf = tlsCert(len);
  cfg.servercert_bytes = len;
  cfg.server_key = &key;
  cfg.tls_version = ESP_TLS_VER_TLS_1_2;
  cfg.ciphersuites_list = CIPHERS;
  session = esp_tls_init();
  if (!session) return ESP_ERR_NO_MEM;
  if (esp_tls_server_session_init(&cfg, fd, session) != ESP_OK ||
      transfer(started, 4000, [] { return esp_tls_server_session_continue_async(session); }) != 0 ||
      esp_tls_set_conn_state(session, ESP_TLS_DONE) != ESP_OK ||
      httpd_sess_set_recv_override(hd, fd, receive) != ESP_OK || httpd_sess_set_send_override(hd, fd, sendData) != ESP_OK ||
      httpd_sess_set_pending_override(hd, fd, [](httpd_handle_t, int) -> int { return esp_tls_get_bytes_avail(session); }) != ESP_OK) {
    releaseSession(session);
    return ESP_FAIL;
  }
  receiving = false;
  httpd_sess_set_transport_ctx(hd, fd, session, releaseSession);
  Serial.printf("TLS handshake %lu ms, internal heap %u -> %u, minimum %u\n", (unsigned long)(millis() - started),
                (unsigned)before, (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL),
                (unsigned)heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL));
  return ESP_OK;
}

static esp_err_t openSession(httpd_handle_t hd, int fd) {
  if (stopping || fcntl(fd, F_SETFL, O_NONBLOCK) < 0 || !tlsTryReserve()) return ESP_FAIL;
  esp_err_t result = handshake(hd, fd);
  tlsRelease();
  return result;
}

static const char PAGE_HEAD[] PROGMEM =
    "<!doctype html><meta charset=utf-8><meta name=viewport content=\"width=device-width,initial-scale=1\"><title>Agent token</title><style>"
    "body{font:16px system-ui,sans-serif;background:#0d0221;color:#e8e4ff;display:grid;place-items:center;min-height:90vh;margin:0}"
    "form,div{display:grid;gap:12px;width:min(90vw,30em)}input,button{font:inherit;padding:10px;border-radius:10px;border:1px solid #6b4fa0;"
    "background:#1a0b3d;color:inherit}button{background:#ff2a6d;border:0}small{color:#a998d6;word-break:break-all}.off{color:#ff2a6d}</style>";

static const char* statusLine(int status) {
  switch (status) {
    case 200: return "200 OK";
    case 202: return "202 Accepted";
    case 400: return "400 Bad Request";
    case 401: return "401 Unauthorized";
    case 403: return "403 Forbidden";
    case 413: return "413 Content Too Large";
    default: return "503 Service Unavailable";
  }
}

static bool header(httpd_req_t* r, const char* name, String& out) {
  size_t n = httpd_req_get_hdr_value_len(r, name);
  if (!n) return true;
  if (n > HEADER_MAX) return false;
  char buf[HEADER_MAX + 1];
  if (httpd_req_get_hdr_value_str(r, name, buf, n + 1) != ESP_OK) return false;
  out = buf;
  return out.length() == n;
}

static bool readBody(httpd_req_t* r, String& out) {
  if (!out.reserve(r->content_len)) return false;
  char buf[512];
  for (size_t left = r->content_len; left;) {
    int n = httpd_req_recv(r, buf, std::min(left, sizeof buf));
    if (n <= 0) return false;
    if (memchr(buf, 0, n) || !out.concat(buf, n)) return false;
    left -= n;
  }
  return true;
}

static void sendText(httpd_req_t* r, int status, const char* body) {
  httpd_resp_set_status(r, statusLine(status));
  httpd_resp_set_type(r, "text/plain");
  httpd_resp_set_hdr(r, "Cache-Control", "no-store");
  httpd_resp_sendstr(r, body);
}

static bool submit(Job& request) {
  {
    std::lock_guard guard(lock);
    if (stopping || state != State::Idle) return false;
    job = std::move(request);
    job.queued = millis();
    state = State::Pending;
  }
  xSemaphoreTake(done, pdMS_TO_TICKS(WAIT_MS));
  std::lock_guard guard(lock);
  if (state == State::Running) {
    state = State::Abandoned;
    return false;
  }
  bool ready = state == State::Done;
  if (ready) request.reply = std::move(job.reply);
  xSemaphoreTake(done, 0);
  job = {};
  state = State::Idle;
  return ready;
}

static esp_err_t dispatch(httpd_req_t* r, Route route) {
  Job request{route};
  if (r->content_len > (route == Route::Mcp ? BODY_MAX : 10)) {
    sendText(r, 413, "Request too large");
    return ESP_FAIL;
  }
  if (!header(r, "Authorization", request.authorization) || !header(r, "Origin", request.origin) || !readBody(r, request.body)) {
    sendText(r, 400, "Bad request");
    return ESP_FAIL;
  }
  if (!submit(request)) {
    sendText(r, 503, "Clock is busy, try again");
    return ESP_OK;
  }
  const auto& reply = request.reply;
  httpd_resp_set_status(r, statusLine(reply.status));
  httpd_resp_set_type(r, reply.type);
  httpd_resp_set_hdr(r, "Cache-Control", "no-store");
  httpd_resp_set_hdr(r, "X-Content-Type-Options", "nosniff");
  if (reply.challenge) httpd_resp_set_hdr(r, "WWW-Authenticate", "Bearer");
  if (route != Route::Mcp) {
    httpd_resp_set_hdr(r, "Content-Security-Policy",
                       "default-src 'none'; style-src 'unsafe-inline'; form-action 'self'; frame-ancestors 'none'; base-uri 'none'");
    httpd_resp_set_hdr(r, "Referrer-Policy", "same-origin");
  }
  return httpd_resp_send(r, reply.body.c_str(), reply.body.length());
}

static esp_err_t onMcp(httpd_req_t* r) { return dispatch(r, Route::Mcp); }
static esp_err_t onAgentPage(httpd_req_t* r) { return dispatch(r, Route::AgentPage); }
static esp_err_t onAgentReveal(httpd_req_t* r) { return dispatch(r, Route::AgentReveal); }

static esp_err_t onMcpOther(httpd_req_t* r) {
  httpd_resp_set_status(r, "405 Method Not Allowed");
  httpd_resp_set_hdr(r, "Allow", "POST");
  httpd_resp_sendstr(r, r->method == HTTP_DELETE ? "No sessions" : "POST only");
  return ESP_OK;
}

static String agentPage(bool reveal, bool wrongPin) {
  String s = FPSTR(PAGE_HEAD);
  if (reveal) {
    s += "<div><input readonly aria-label=\"Agent token\" value=";
    s += authAgentToken();
    s += ">";
    s += "<small>SHA-256 ";
    s += tlsFingerprint();
    s += "</small></div>";
  } else {
    s += "<form method=post><input name=pin type=password inputmode=numeric pattern=\"[0-9]{6}\" maxlength=6 autocomplete=off aria-label=PIN "
         "placeholder=\"Clock TLS PIN\" autofocus required>";
    if (wrongPin) s += "<small class=off>Wrong PIN</small>";
    s += "<button>Show</button></form>";
  }
  return s;
}

static McpReply process(const Job& j) {
  if (j.route == Route::Mcp) return mcpHandle(j.body, j.authorization, j.origin);
  if (j.route == Route::AgentPage) return {200, "text/html", agentPage(false, false), false};
  if (!allowedOrigin(j.origin)) return {403, "text/plain", "Origin not allowed", false};
  if (j.body.length() != 10 || !j.body.startsWith("pin=") || !authPairAgent(j.body.substring(4))) {
    if (!authPairingPin()[0]) appPinChanged();
    return {403, "text/html", agentPage(false, true), false};
  }
  appPinChanged();
  if (!authAgentEnabled() && !authAgentSet(true)) return {503, "text/plain", "Cannot save token", false};
  return {200, "text/html", agentPage(true, false), false};
}

void httpsLoop() {
  {
    std::lock_guard guard(lock);
    if (state != State::Pending || millis() - job.queued >= WAIT_MS) return;
    state = State::Running;
  }
  auto reply = process(job);
  std::lock_guard guard(lock);
  if (state == State::Abandoned) {
    job = {};
    state = State::Idle;
  } else {
    job.reply = std::move(reply);
    state = State::Done;
    xSemaphoreGive(done);
  }
}

void httpsBegin() {
  if (server || !tlsKey()) return;
  if (!done) done = xSemaphoreCreateBinary();
  httpd_config_t c = HTTPD_DEFAULT_CONFIG();
  c.server_port = 443;
  c.ctrl_port++;
  c.stack_size = 10240;
  c.max_req_hdr_len = 2048;
  c.max_open_sockets = 1;
  c.lru_purge_enable = true;
  c.core_id = 1;
  c.task_priority = 1;
  c.open_fn = openSession;
  c.close_fn = [](httpd_handle_t hd, int fd) {
    if (httpd_sess_get_transport_ctx(hd, fd)) close(fd);
  };
  stopping = false;
  if (!done || httpd_start(&server, &c) != ESP_OK) {
    stopping = true;
    server = nullptr;
    Serial.println("HTTPS failed to start");
    return;
  }
  static const httpd_uri_t routes[] = {
      {"/mcp", HTTP_POST, onMcp, nullptr},
      {"/mcp", HTTP_GET, onMcpOther, nullptr},
      {"/mcp", HTTP_DELETE, onMcpOther, nullptr},
      {"/agent", HTTP_GET, onAgentPage, nullptr},
      {"/agent", HTTP_POST, onAgentReveal, nullptr},
  };
  for (const httpd_uri_t& u : routes) {
    if (httpd_register_uri_handler(server, &u) != ESP_OK) {
      Serial.println("HTTPS route registration failed");
      httpsStop();
      return;
    }
  }
  Serial.println("HTTPS on 443");
}

bool httpsStop() {
  if (!server) return true;
  {
    std::lock_guard guard(lock);
    stopping = true;
    if (state == State::Pending) {
      state = State::Idle;
      xSemaphoreGive(done);
    }
  }
  if (httpd_stop(server) != ESP_OK) {
    Serial.println("HTTPS stop failed");
    return false;
  }
  server = nullptr;
  return true;
}
