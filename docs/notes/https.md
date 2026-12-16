# HTTPS

- `/mcp` and `/agent` use IDF HTTPD with nonblocking ESP-TLS on 443 to bound handshake time. Port 80 keeps the PIN-cookie phone page, refuses Bearer auth and answers `/mcp` with 403.
- Identity (`src/tls.cpp`): on first boot the clock generates a P-256 key with PSA and a self-signed ECDSA-SHA256 certificate (v3, random 128-bit serial, CN `<name>`, SAN `<name>.local`, CA:false, digitalSignature, valid 2026 to 2099). Expiry and hostname don't matter to pinning clients; the SAN lets hostname-verifying clients trust the file (`NODE_EXTRA_CA_CERTS`).
- Key and certificate are stored in one NVS blob (`tls/id`, 32-byte raw scalar plus DER) so a power cut can't leave a mismatched pair. At boot the scalar is imported as a volatile PSA key (sign-only, not exportable) and the RAM copy is zeroized. esp-tls gets the key ID (`ESP_KEY_SOURCE_PSA`), so the server heap never holds key bytes and sessions don't re-parse the key. The key is never logged or served.
- Use `MBEDTLS_PK_ALG_ECDSA` on import to match the SDK's deterministic ECDSA policy. `ANY_HASH` covers SHA-256 and SHA-384, not a different signing mode. The stored key and certificate stay unchanged.
- No flash encryption: someone with the board and a USB cable can read the key from flash. Accepted for a home clock; regenerating the certificate fixes a leak. NVS keeps the old blob until its page is erased.
- Pinning: Casona stores the certificate's SHA-256 (trust on first use). The Settings TLS row shows the first 8 hex digits; tapping its button twice regenerates the key and certificate (the pin changes and the HTTPS server restarts). `/api/agent` returns the full fingerprint as `fp`.
- One keep-alive socket, TLS 1.2 ECDHE-ECDSA with AES-GCM only, 4 s handshake timeout. See [dependencies](dependencies.md) for the local SDK patch.
- The handler queues requests (MCP body up to 4 KB, Authorization/Origin up to 128 bytes) to the main loop because the `app*` functions aren't thread-safe. A 5 s timeout returns 503; a running job may still finish.
- `/agent` requires a one-use six-digit code from the Settings TLS lock button (60 s, five guesses), never the phone PIN or cookie. Legacy agent tokens no longer work.
- TLS setup requires 60,000 free internal bytes and an 18,000-byte contiguous block. Serial reports handshake time and heap; `/api/state` reports `heap`, `heapMin` and `heapBlock`.
