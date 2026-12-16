# OTA

- Partition table already had two 3 MB app slots (`app0`/`app1`) plus `otadata`; no repartition, NVS stays at 0x9000.
- `POST /api/ota` (multipart, field any name) streams into the idle slot with `Update`; magic byte and image checksum are checked by `Update`/`esp_ota_end`, so garbage and truncated images return 400 and the clock keeps running. Rejected while an alarm rings.
- Rollback: the bootloader has `APP_ROLLBACK_ENABLE`; `verifyRollbackLater()` (must be `extern "C"` to override the core's weak C symbol) keeps a new image in PENDING_VERIFY until it has run 30 s with WiFi up, then `esp_ota_mark_app_valid_cancel_rollback()`. A build that crashes or reboots before that boots back into the previous slot. Verified with a test build (`-DOTA_ROLLBACK_TEST`) that reboots unconfirmed.
- A build that boots but never gets WiFi stays pending; the next reboot rolls it back.
- Version: `FW_VERSION_CODE` build flag = `MAJOR*1000000 + MINOR*1000 + PATCH`, each part 0–999; unset means 0, shown as `dev`. `fwVersion()` in `src/version.hpp` formats it; shown in device and web Settings, `/api/state` `version` and MCP `get_status`.
- `/api/state` reports `fw` (first 8 hex of the image's ELF SHA-256, unique per build) and `slot` to see which image runs.
- Upload: `pio run -e ota -t upload` (runs `scripts/ota.sh`; `CLOCK_HOST` defaults to `neonclock.local`, auth via a PIN-cookie file in `CLOCK_COOKIE`; the Bearer token no longer works on port 80), or the Firmware row in web Settings.
- The device shows an Updating screen with a progress bar (from Content-Length) and stops audio first.
- A user-requested restart (device Settings, `/api/reboot`, MCP `reboot`) marks a pending OTA image valid first: the UI was working, and without this a restart within 30 s of an update rolled back to the old build.
