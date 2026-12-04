# Weather

- Open-Meteo forecast (no key) over HTTPS from a short-lived FreeRTOS task on core 0 (priority 1, below the audio task) so the TLS handshake never blocks the UI or web server.
- TLS trust is pinned to Let's Encrypt ISRG Root X1 and X2 (`src/weather.cpp`); open-meteo chains YE1 -> Root YE -> X2. If Let's Encrypt stops cross-signing to X2, add the new root.
- Fetch on boot after WiFi, then every 30 min; after a failure retry in 2 min and keep the last value. No fetch starts while ringing.
- City search runs in the phone browser against Open-Meteo geocoding (CORS open), so the clock only stores lat/lon and a 31-char name in `Config`.
- Temps are stored in °C and converted for display; `Config.fahrenheit` defaults off.
- Data older than 1 h shows greyed with its age in hours.
- `/api/state` reports free internal heap (`heap`, `heapMin`) to check TLS headroom without serial.
- The fetch runs in its own function so the TLS client is destroyed before `vTaskDelete`; deleting the task inside that scope leaked about 45 KB of internal heap per fetch (mbedTLS allocates internally in this core).
- On the clock face the weather shares the date row inside the face sprite: date left (year dropped while weather is shown, so the row fits 320 px), icon + temp + high/low right-aligned. New data or a units/place change forces the next face redraw.
