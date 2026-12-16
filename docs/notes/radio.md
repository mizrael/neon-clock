# Radio

- ESP32-audioI2S pinned to tag 4.0.1 (Arduino core 4.0.0). Input buffer goes to PSRAM automatically. On core 4 its HTTPS streams verify against the built-in CA bundle (it used `setInsecure()` before).
- One audio task on core 0 owns I2S0 and the `Audio` object; UI sends commands through a queue (play/stop/beeps/tone/volume), so touch and the 4 MHz display bus never touch audio. Queued Play commands coalesce to the last one, so fast prev/next taps don't queue blocking connects ahead of an alarm. Beeps/tones are written straight to I2S while the stream is stopped.
- ESP32-audioI2S 4.0.1 enforces at least 21 steps. Convert its normalized level back to the clock level and return `40 log10(level / 14)` dB to preserve the old `(level / 14)²` gain. Level 10 stays at 51% amplitude; beeps stay at 30%.
- Stations: up to 8 in NVS namespace `radio` (one blob), seeded with SomaFM Groove Salad + BBC World Service.
- Station search runs on the phone against radio-browser.info (CORS allowed), MP3/AAC only; add/remove via `/api/station/*` (see web.md). Server validates http(s) URLs < 192 chars and JSON-escapes output.
- The LAN server is stopped during WiFi setup (the portal needs port 80).
- Alarm sounds (premade/custom/radio) and fallback: see sounds.md. Deleting a station remaps `alarmSound`/`radioIndex` (deleted alarm station -> beeps). Volume minimum is 1 so the alarm can never be silent.
- WiFi modem sleep is off (`WiFi.setSleep(false)` on connect). Stutter check: input buffer ~260 KB full, library decode-task worst gap 35-46 ms vs ~186 ms I2S DMA buffer, unaffected by web polling or display redraws; audible stutter comes from stream/network drops (decoder re-inits).
