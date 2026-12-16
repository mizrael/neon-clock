#include "tls.hpp"

#include <Arduino.h>
#include <Preferences.h>
#include <atomic>
#include <mbedtls/pk.h>
#include <mbedtls/platform_util.h>
#include <mbedtls/x509_crt.h>
#include <psa/crypto.h>

static const size_t KEY_BYTES = 32, CERT_MAX = 600;
static uint8_t cert[CERT_MAX];
static size_t certLen;
static psa_key_id_t key;
static char fingerprint[65];
static String certHost;
static std::atomic_flag reserved = ATOMIC_FLAG_INIT;

bool tlsTryReserve() {
  if (reserved.test_and_set()) return false;
  if (heap_caps_get_free_size(MALLOC_CAP_INTERNAL) >= 60000 && heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL) >= 18000)
    return true;
  reserved.clear();
  return false;
}

void tlsRelease() { reserved.clear(); }

static psa_key_attributes_t attributes(psa_key_usage_t extra) {
  psa_key_attributes_t a = PSA_KEY_ATTRIBUTES_INIT;
  psa_set_key_type(&a, PSA_KEY_TYPE_ECC_KEY_PAIR(PSA_ECC_FAMILY_SECP_R1));
  psa_set_key_bits(&a, 256);
  psa_set_key_usage_flags(&a, PSA_KEY_USAGE_SIGN_HASH | extra);
  psa_set_key_algorithm(&a, MBEDTLS_PK_ALG_ECDSA(PSA_ALG_ANY_HASH));
  return a;
}

static void dropKey() {
  if (key) psa_destroy_key(key);
  key = 0;
  fingerprint[0] = 0;
  certHost.clear();
  certLen = 0;
}

static bool importKey(const uint8_t* raw) {
  psa_key_attributes_t a = attributes(0);
  return psa_import_key(&a, raw, KEY_BYTES, &key) == PSA_SUCCESS;
}

static bool writeCert(const char* name) {
  mbedtls_pk_context pk;
  mbedtls_x509write_cert w;
  mbedtls_pk_init(&pk);
  mbedtls_x509write_crt_init(&w);
  uint8_t serial[16];
  esp_fill_random(serial, sizeof serial);
  serial[0] = (serial[0] & 0x7F) | 0x40;
  char subject[40], host[40];
  snprintf(subject, sizeof subject, "CN=%s", name);
  snprintf(host, sizeof host, "%s.local", name);
  mbedtls_x509_san_list san = {};
  san.node.type = MBEDTLS_X509_SAN_DNS_NAME;
  san.node.san.unstructured_name.p = (unsigned char*)host;
  san.node.san.unstructured_name.len = strlen(host);
  static uint8_t buf[CERT_MAX];
  int n = -1;
  if (mbedtls_pk_wrap_psa(&pk, key) == 0) {
    mbedtls_x509write_crt_set_version(&w, MBEDTLS_X509_CRT_VERSION_3);
    mbedtls_x509write_crt_set_md_alg(&w, MBEDTLS_MD_SHA256);
    mbedtls_x509write_crt_set_subject_key(&w, &pk);
    mbedtls_x509write_crt_set_issuer_key(&w, &pk);
    if (mbedtls_x509write_crt_set_serial_raw(&w, serial, sizeof serial) == 0 && mbedtls_x509write_crt_set_subject_name(&w, subject) == 0 &&
        mbedtls_x509write_crt_set_issuer_name(&w, subject) == 0 &&
        mbedtls_x509write_crt_set_validity(&w, "20260101000000", "20991231235959") == 0 &&
        mbedtls_x509write_crt_set_subject_alternative_name(&w, &san) == 0 &&
        mbedtls_x509write_crt_set_basic_constraints(&w, 0, -1) == 0 &&
        mbedtls_x509write_crt_set_key_usage(&w, MBEDTLS_X509_KU_DIGITAL_SIGNATURE) == 0)
      n = mbedtls_x509write_crt_der(&w, buf, sizeof buf);
  }
  mbedtls_x509write_crt_free(&w);
  mbedtls_pk_free(&pk);
  if (n <= 0) return false;
  memcpy(cert, buf + sizeof buf - n, n);
  certLen = n;
  certHost = host;
  return true;
}

static bool computeFingerprint() {
  uint8_t h[32];
  size_t len;
  if (psa_hash_compute(PSA_ALG_SHA_256, cert, certLen, h, sizeof h, &len) != PSA_SUCCESS || len != sizeof h) return false;
  for (int i = 0; i < 32; i++) snprintf(fingerprint + 2 * i, 3, "%02x", h[i]);
  return true;
}

static bool create(const char* name) {
  dropKey();
  psa_key_attributes_t a = attributes(PSA_KEY_USAGE_EXPORT);
  psa_key_id_t fresh;
  if (psa_generate_key(&a, &fresh) != PSA_SUCCESS) return false;
  uint8_t blob[KEY_BYTES + CERT_MAX];
  size_t rawLen = 0;
  bool ok = psa_export_key(fresh, blob, KEY_BYTES, &rawLen) == PSA_SUCCESS && rawLen == KEY_BYTES;
  psa_destroy_key(fresh);
  ok = ok && importKey(blob) && writeCert(name);
  if (ok) {
    memcpy(blob + KEY_BYTES, cert, certLen);
    Preferences p;
    ok = p.begin("tls", false) && p.putBytes("id", blob, KEY_BYTES + certLen) == KEY_BYTES + certLen;
    p.end();
  }
  mbedtls_platform_zeroize(blob, sizeof blob);
  if (!ok) dropKey();
  return ok;
}

bool tlsBegin(const char* name) {
  if (psa_crypto_init() != PSA_SUCCESS) return false;
  uint8_t blob[KEY_BYTES + CERT_MAX];
  Preferences p;
  if (!p.begin("tls", false)) return false;
  bool exists = p.isKey("id");
  size_t len = p.getBytesLength("id");
  if (len > KEY_BYTES && len <= sizeof blob) len = p.getBytes("id", blob, sizeof blob);
  else len = 0;
  p.end();
  bool ok = len > KEY_BYTES && importKey(blob);
  if (ok) {
    certLen = len - KEY_BYTES;
    memcpy(cert, blob + KEY_BYTES, certLen);
    mbedtls_x509_crt crt;
    mbedtls_x509_crt_init(&crt);
    if (mbedtls_x509_crt_parse_der_nocopy(&crt, cert, certLen) == 0) {
      const auto& san = crt.subject_alt_names.buf;
      if (san.tag == (MBEDTLS_ASN1_CONTEXT_SPECIFIC | MBEDTLS_X509_SAN_DNS_NAME))
        certHost = String(reinterpret_cast<const char*>(san.p), san.len);
    }
    mbedtls_x509_crt_free(&crt);
  }
  mbedtls_platform_zeroize(blob, sizeof blob);
  if (!exists) ok = create(name);
  ok = ok && computeFingerprint();
  if (!ok) dropKey();
  Serial.printf("TLS %s, SHA-256 %s\n", ok ? "ready" : "failed", ok ? fingerprint : "-");
  return ok;
}

bool tlsRegenerate(const char* name) {
  bool ok = create(name) && computeFingerprint();
  Serial.printf("TLS %s, SHA-256 %s\n", ok ? "regenerated" : "failed", ok ? fingerprint : "-");
  if (!ok) {
    dropKey();
    tlsBegin(name);
  }
  return ok;
}

const uint8_t* tlsCert(size_t& len) {
  len = certLen;
  return cert;
}

uint32_t tlsKey() { return key; }

const char* tlsFingerprint() { return fingerprint; }

const char* tlsHostname() { return certHost.c_str(); }
