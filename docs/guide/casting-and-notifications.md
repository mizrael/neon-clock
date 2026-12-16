# Casting and notifications

## DLNA casting (Android)

The clock is a DLNA/UPnP speaker. Anyone on the same WiFi can cast to it, like any network speaker; the PIN doesn't apply.

1. Install **BubbleUPnP** (or Hi-Fi Cast, or any UPnP control point).
2. Pick the renderer **Neon Clock** (or "Neon Clock (name)" for a renamed clock).
3. Play music. The clock shows the title and "DLNA"; pause, stop and volume work both ways.

- Formats: MP3, AAC, FLAC, WAV and live streams. M4A/ALAC files aren't advertised.
- An alarm or timer always wins; a voice message pauses the cast and resumes it; starting the radio stops the cast and vice versa.
- If the clock doesn't appear: check DLNA is on (clock Settings or web Settings cast row), then refresh the renderer list or toggle the phone's WiFi.

iPhone AirPlay isn't supported.

## Play any URL

Send any http(s) stream or file to the clock:

```sh
curl -b jar --data-urlencode url=https://example.com/song.mp3 http://neonclock.local/api/play   # jar from /api/pair, see the API page
```

It follows the same rules as a cast and shows "URL" as the source. Agents can do the same with the [`play_url` tool](mcp.md#tools).

## Notifications

The clock can POST an event to one URL. In web Settings → Webhook: enter the URL, switch it on, press ▶ to send a test.

| Event | `detail` |
|---|---|
| `alarm_ringing` | alarm time, `HH:MM` |
| `alarm_stopped` | `device`, `remote` or `timeout` |
| `alarm_snoozed` | `device` or `remote` |
| `timer_done` | |
| `radio_started` | station name |
| `radio_stopped` | `stopped`, `alarm`, `timer`, `cast`, `url`, `preview` or `voice` |
| `test` | `webhook test` |

Body:

```json
{"event":"alarm_ringing","device":"neonclock","time":"2026-12-05T06:30:00-0500","detail":"06:30"}
```

Headers include `Title: Neon Clock: alarm ringing` and `Tags: alarm_clock`.

### ntfy push notifications

1. Install the [ntfy](https://ntfy.sh) app and subscribe to a long, random topic of your own (anyone who guesses it can read your notifications).
2. Set the webhook URL to `https://ntfy.sh/<your-topic>` and switch it on.
3. Press ▶: a "Neon Clock: test" notification arrives.

The topic name is the only secret; anyone who knows it can read the notifications.

Sending is best-effort: it runs in the background with 4 s timeouts, waits while the weather is refreshing or memory is low, and drops events older than a minute.
