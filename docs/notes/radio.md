# Radio

- ESP32-audioI2S pinned to tag 4.0.1 (Arduino core 4.0.0). Input buffer goes to PSRAM automatically. On core 4 its HTTPS streams verify against the built-in CA bundle (it used `setInsecure()` before).
- One audio task on core 0 owns the `Audio` object. The UI queues commands independently of the [display bus](display.md). Play commands coalesce to the last one so rapid taps don't queue blocking connects ahead of an alarm. See [audio](audio.md) for I2S routing.
- ESP32-audioI2S 4.0.1 enforces at least 21 steps. Convert its normalized level back to the clock level and return `40 log10(level / 14)` dB to preserve the old `(level / 14)²` gain. Level 10 stays at 51% amplitude; beeps stay at 30%.
- Stations: up to 32 in LittleFS `/stations.json`, written to `/stations.tmp` then renamed. NVS (20 KB, also holds the TLS key and cert) couldn't take a 7.7 KB blob rewritten in place. Seeded with SomaFM Groove Salad + BBC World Service.
- Migration: the old NVS `radio/list` blob (8 slots) is copied in order, so `radioIndex` and alarm sound indexes stay valid; the key is erased only after the JSON write succeeds. LittleFS mounts before stations load.
- `POST /api/station/move` reorders and remaps `radioIndex` and alarm sounds like a delete does. Names are cut on a UTF-8 boundary (48 bytes); `/api/play` titles too (64).
- Station search runs on the phone against radio-browser.info (CORS allowed), MP3/AAC only, 400 ms debounce, deduped by URL and name+bitrate. Preview plays `url_resolved` through `/api/play` (title = name) and hits `/json/url/<uuid>` to count a click. The page shows "Previewing" while the cast source is URL and the title is a prefix of the previewed name. Add/remove/move via `/api/station/*` (see web.md). Server validates http(s) URLs < 192 chars and JSON-escapes output.
- The LAN server is stopped during WiFi setup (the portal needs port 80).
- Alarm sounds (premade/custom/radio) and fallback: see sounds.md. Deleting a station remaps `alarmSound`/`radioIndex` (deleted alarm station -> beeps). Volume minimum is 1 so the alarm can never be silent.
- WiFi modem sleep is off (`WiFi.setSleep(false)` on connect). Stutter check: input buffer ~260 KB full, library decode-task worst gap 35-46 ms vs ~186 ms I2S DMA buffer, unaffected by web polling or display redraws; audible stutter comes from stream/network drops (decoder re-inits).
