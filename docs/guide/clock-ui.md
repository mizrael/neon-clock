# Clock UI

Tap targets are big on purpose; the panel is resistive, so press firmly.

## Clock face

![Clock face](../screenshots/device-clock.png)

- **Top bar:** bell (alarms), hourglass (timer, yellow while running), radio (green while playing), gear (settings).
- **Middle:** time, then date on the left and weather on the right (icon, temperature, today's high/low). Weather older than an hour turns grey with its age.
- **Bottom:** the next alarm, and on the left the timer countdown while one runs.

### Minimal face

![Minimal face](../screenshots/device-minimal.png)

With **Minimal face** on (Settings), the clock shows only the time, with the date and temperature on the top row. Tap anywhere to bring back the icons, the next alarm and the timer; that first tap only reveals them. They hide again 8 seconds after your last touch. Alarms and the timer still ring as usual.

## Alarms

![Alarm list](../screenshots/device-alarms.png)

- The list shows up to 6 alarms with their days. The bell on the right turns an alarm on or off.
- Tap an alarm to edit it, or **+** to add one; **←** goes back.

In the editor:

- **+/−** above and below the hours and minutes; hold to repeat.
- **Day buttons** M–S: none selected means the alarm rings once.
- **Sunrise button** (top right): gentle wake-up. The sound fades in over a minute while a sunrise rises on screen.
- **Sound button** (bottom left): cycles Beep, Chime, Rising, your uploaded sound and the radio stations, and plays a preview.
- **✓** saves; the trash button deletes (tap twice).

## Ringing

When an alarm rings, the screen shows the time with two large buttons:

- **Zz** snoozes for 9 minutes.
- **✕** stops it.

An alarm stops by itself after 10 minutes. The timer ring has a single Stop button and stops after 2 minutes.

## Timer

![Timer](../screenshots/device-timer.png)

- **Presets:** 5, 10, 15, 20, 30 min and 1 h start immediately.
- **Pencil:** custom time. +/− for minutes (1) and seconds (5), hold to repeat, ▶ to start. It remembers the last custom time until a restart.
- **Sound button** (bottom right): cycles the timer sound and plays a 3 s preview.
- **While running:** −1 min, pause/resume, +1 min, and ✕ to cancel.

Timers are kept in memory only; a restart or update clears a running timer.

## Radio

![Radio](../screenshots/device-radio.png)

- **⏮ ⏭** switch station; **▶/■** play or stop.
- The source line shows the station, or "DLNA"/"URL" with the title while something is being cast. A station previewed from the web search shows as "URL" with its name.
- Add or search stations on the [web Radio tab](web-ui.md#radio).

## Settings

![Settings](../screenshots/device-settings.png)

Drag the list or use **▲/▼** to scroll; a short tap never scrolls.

| Row | What it does |
|---|---|
| WiFi | Network name and status; the button starts WiFi setup again. |
| Address + PIN | The web address and PIN for pairing; the button resets the PIN to 0000 (shown only if it isn't 0000). |
| Volume | −/+ with a beep preview. |
| Brightness | −/+ dims the whole screen. |
| Theme | Cycles Neon Night, Sunset Chrome, Terminal. |
| DLNA | Lets casting apps see the clock, or hides it. |
| Animations | Turns the animated theme on or off (grid scroll and glow, chrome shine, terminal cursor). Paused at brightness 1 and on other screens. |
| Minimal face | Shows only time, date and temperature until you tap. |
| TLS | Shows the certificate fingerprint prefix. Tap the lock for a one-time [pairing code](mcp.md). Tap the right-hand regenerate button twice within 3 s to replace the certificate and key. |
| Firmware | The firmware version (`dev` for a local build) and its build hash. |
| Restart | Tap the button, then tap again within 3 s (it turns red) to restart. Settings and alarms are kept; a running timer is lost. |
