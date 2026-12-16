# Dependencies

Platform and library pins: [platformio.ini](../../platformio.ini). TLS revisions and SHA-256 digests: [clock_tls.py](../../scripts/clock_tls.py).

- Core: PlatformIO `espressif32@9.0.0` (Arduino 4.0.0, ESP-IDF 6.1.1). Arduino 2.0.17 used the unsupported Mbed TLS 2.28.7.
- arduino-esp32 advisories: all fixed in 4.0.0 (the newest, GHSA-w887-pg2w-mfj2 and GHSA-vqp8-ppw3-8mc7, were fixed after 3.3.11).
- ESP-IDF 6.1.1 advisories: the open ones are for Bluetooth, ESP-TEE, JPEG, Thread and protocomm (not used here). lwIP DNS GHSA-ch63-jxm5-vmvf needs `LWIP_DNS_MAX_HOST_IP` > 1, and the build uses 1.
- `lovyan03/LovyanGFX@1.3.1` (MIT and BSD-2-Clause), released 2026-11-29, active, no advisories.
- `schreibfaul1/ESP32-audioI2S#4.0.1` (GPL-3.0), released 2026-10-25, active, no advisories.
- `bblanchon/ArduinoJson@7.4.3` (MIT), the latest release, active, no advisories.

## Local TLS backport

- Stock IDF `051e4c4e` ships Mbed TLS 4.1.1 and TF-PSA-Crypto 1.1.1. Use [Espressif's update](https://github.com/espressif/esp-idf/commit/7c456f8d7d4d203da8de73ef5de1f73f8c750aed) to `7a40aa86` for [4.1.2](https://github.com/Mbed-TLS/mbedtls/releases/tag/mbedtls-4.1.2) and [1.1.2](https://github.com/Mbed-TLS/TF-PSA-Crypto/releases/tag/tf-psa-crypto-1.1.2) (Apache-2.0 OR GPL-2.0-or-later). This is a local backport, not a new Arduino release.
- Installed `49bc1359` ([source `f779a7d`](https://github.com/mizrael/neon-clock/commit/f779a7db5c34b448b59401ce782758d23acabb62)) used PlatformIO Core 6.2.0, Python 3.14.5, Xtensa GCC 15.2.0+20251204 and the 4.0.0 ESP32-S3 SDK. The ID is the ELF hash prefix, not a guaranteed repeatable build ID.
- Build the current checkout with `pio run -e esp32-s3-n16r8 -j 2` and `curl` on PATH. The [HTTPS follow-up](https.md) is not part of `49bc1359`.
- The hook rebuilds the SDK's C object lists with its flags, retaining the CA bundle and omitting two empty ML-DSA stubs removed upstream. The map must load `lib{esp-tls,mbedtls,mbedtls_2,mbedx509,tfpsacrypto}.a` from `.pio/clock-tls/sdk`, not the shared SDK.
- [CVE-2026-115492](https://mbed-tls.readthedocs.io/en/latest/security-advisories/mbedtls-security-advisory-2026-11-aes-rom-tables/): hardware AES stays enabled; disable ROM tables for the software fallback. `aes.c.obj` tables move to RAM (+8,752 bytes total static RAM). The flash `FSb` is Camellia, not used by the AES-GCM-only clock server.
- Variable-length TLS buffers are off (CVE-2026-115488). Recheck the upstream fixes and AES configuration before dropping this hook on an SDK upgrade.
