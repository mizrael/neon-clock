# Web UI

Open `http://<name>.local` (or the clock's IP) on a phone or computer on the same WiFi and enter the PIN once. Changes save as you make them; "saved ✓" confirms each alarm.

Long-press any icon button (about half a second) to see what it does without pressing it. Keyboard focus shows the same label.

The header shows the time, date, weather, a running timer (hourglass) and the next alarm (bell).

## Alarms

![Alarms tab](../screenshots/web-alarms.png)

Each card is one alarm:

- **Time** and the **on/off switch**.
- **Day chips** M–S (none = once).
- **Sound** picker, the **sunrise chip** (gentle wake-up), **▶** preview and **trash** delete.
- **+ Alarm** adds one (up to 6).

If the alarms change on the clock or another phone while you're editing, the page reloads them and retries.

## Timer

![Timer tab](../screenshots/web-timer.png)

- **Presets** 5–60 min, or type minutes and seconds and press ▶ or Enter (0:10 to 99:59).
- **Sound** picker with ▶ preview.
- **While running:** the countdown with pause/resume and ✕ cancel. While it rings, a Stop button.

## Radio

![Radio tab](../screenshots/web-radio.png)

- **⏮ ▶/■ ⏭** control playback. While a cast plays, the title line shows "▶ DLNA" or "▶ URL".
- **Station list:** ▶ plays a station, drag ⠿ to reorder, trash removes it. Up to 32 stations; the counter next to search shows how many are saved.
- **Search:** type a name and results from radio-browser.info replace the list; ✕ clears it. Each result shows country, codec, bitrate and short tags.
- **▶ on a result** plays it without saving it. The player shows "Previewing" with ■ stop and **+** to save it. Alarms still win, as with any URL.
- **+** saves a result; ✓ marks stations you already have. When the list is full, **+** is disabled until you remove one.
- **Stream URL:** paste an `http(s)://` stream and press **+**.

## Voice

- **Hold to talk:** hold the mic, speak, release. The clock plays the message right away. It needs a secure context (HTTPS or localhost), so on plain `http://` most phones only show the file button.
- **File:** send a recording up to 30 s (MP3, WAV, AAC/M4A; Apple Lossless isn't supported). The page converts it so the clock can play it.
- Voice pauses the radio or a cast and resumes it afterwards. It's refused while an alarm rings.

## Settings

![Settings tab](../screenshots/web-settings.png)

| Card | What it does |
|---|---|
| Volume, Brightness | Sliders, applied on release. |
| Custom sound | Upload an MP3 or WAV (up to 4 MB) to use as an alarm sound; trash removes it. |
| City | Search a city for weather; the switch picks °C or °F. |
| PIN | Type a new 4-digit PIN and press ✓; the switch turns pairing on or off. The cast row switches DLNA; the wave row switches animations, the next row the minimal clock face, (clock and page; the page stays still if your device asks for reduced motion). |
| Theme | Neon Night, Sunset Chrome, Terminal, Soft Cards. Every phone and the clock follow it. |
| Name | The clock's network name: `<name>.local`, the casting name and the agent name. |
| Webhook | URL, on/off switch and ▶ test. See [notifications](casting-and-notifications.md#notifications). |
| Agent access | Pair over HTTPS with a one-time code from the clock's TLS lock, or revoke all agents. See [MCP](mcp.md). |
| Restart | Restarts the clock after a confirmation; the page waits and reloads when it is back. |
| Firmware | Shows the running version and build hash. Pick a `firmware.bin` to update over WiFi. The clock shows a progress bar, restarts, and rolls back on its own if the new build fails. |
