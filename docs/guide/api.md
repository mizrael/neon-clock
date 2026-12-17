# HTTP API

Everything the web page does goes through this API on port 80. Bodies are form-encoded (`-d key=value`); responses are `ok` as text unless noted. Source of truth: `src/web.cpp`, `src/dlna.cpp`, `src/mcp.cpp`.

```sh
export CLOCK=http://neonclock.local
```

## Auth

When the PIN is on (default), every `/api/*` call except `/api/pair` needs the **PIN cookie**: `POST /api/pair pin=0000` sets an `HttpOnly` cookie `t=…`. Five wrong PINs lock pairing for a minute (403). The agent Bearer token works only on `https://<name>.local/mcp`; port 80 refuses it.

Missing or wrong credentials return **401** `Not paired`. With the PIN off, everything is open on the LAN.

```sh
curl -c jar -d pin=0000 $CLOCK/api/pair     # cookie in ./jar
curl -b jar $CLOCK/api/state
alias clk='curl -sS -b jar'
```

Common errors: **400** bad parameter (the text says which), **401** not authorized, **409** conflict (something is ringing, a list is full, or alarms changed elsewhere).

## State

`GET /api/state` returns JSON:

```json
{"name":"neonclock","alarms":[{"h":6,"m":30,"on":true,"days":31,"sound":-3,"gentle":true}],"alarmRev":8,
 "theme":0,"volume":7,"brightness":3,"pinOn":true,"dlna":true,"ringing":false,
 "timer":{"state":1,"left":295,"sound":3,"sounds":["Beep","Chime","Rising","Bell","Marimba","Ring"]},
 "radio":{"on":true,"index":3},"stationMax":32,"cast":{"state":0,"title":"","source":"DLNA"},
 "stations":[{"name":"Synthwave Radio","url":"http://example.com/stream.mp3"}],
 "sounds":[{"id":-1,"name":"Beep"},{"id":-2,"name":"Chime"},{"id":-3,"name":"Rising"},{"id":0,"name":"Synthwave Radio"}],
 "custom":{"path":"/alarm.mp3","size":81234},"voice":"Played","voiceSeq":2,
 "wx":{"place":"Your City","f":false,"t":2.6,"hi":5.7,"lo":-1.3,"code":3,"day":1,"age":986},
 "version":"v1.2.0","fw":"6d1b2143","slot":"app1","heap":117132,"heapMin":49976,"heapBlock":42996}
```

| Field | Meaning |
|---|---|
| `alarms[]` | `h` 0–23, `m` 0–59, `on`, `days` bitmask (bit 0 = Mon … bit 6 = Sun, 0 = once), `sound` (see below), `gentle` |
| `alarmRev` | Revision; send it as `rev` when changing alarms |
| `theme` | 0 Neon Night, 1 Sunset Chrome, 2 Terminal, 3 Soft Cards |
| `volume` / `brightness` | 1–10 / 1–5 |
| `timer.state` | 0 off, 1 running, 2 paused, 3 ringing; `left` in seconds |
| `cast.state` | 0 stopped, 1 loading, 2 playing, 3 paused; `source` is `DLNA` or `URL` |
| `sounds[]` | Alarm sound ids: -1 Beep, -2 Chime, -3 Rising, -4 Custom (when uploaded), 0+ station index |
| `wx` | Weather: `place`, `f` (°F), °C values `t`/`hi`/`lo`, WMO `code`, `day`, `age` in seconds. Absent values until the first fetch. |
| `animations` | Animated themes on |
| `minimalFace` | Minimal clock face on |
| `perf` | `frameUs`: average animation frame time (0 when not animating); `loopMs`: longest main-loop pass in the last 5 s |
| `version` | Firmware release, `vX.Y.Z`, or `dev` for a local build. Builds before this field omit it. |
| `fw`, `slot` | Running firmware hash and OTA slot |
| `mic` | Microphone level in dBFS over the last 100 ms (-120 = no signal). Only on models with a mic (neonclock-40). |
| `heap`, `heapMin`, `heapBlock` | Free internal RAM now, lowest since boot and largest contiguous free block, in bytes |

## Endpoints

| Method and path | Parameters | Notes |
|---|---|---|
| `POST /api/pair` | `pin` | Sets the cookie. 403 wrong PIN or locked. |
| `POST /api/pin` | `pin` 4 digits, `on` 0/1 | Changes the PIN; re-issues the cookie. |
| `POST /api/alarm` | `rev`, `i` (-1 = new, else index), `h` 0–23, `m` 0–59, `days` 0–127, `on` 0/1, `s` sound id, `g` 0/1 (gentle, default 1) | 409 if `rev` is stale or 6 alarms exist. |
| `POST /api/alarm/del` | `rev`, `i` | |
| `POST /api/preview` | `s` sound id | Plays a few seconds. |
| `POST /api/ring` | `a` = `snooze` or anything else to stop | Only while an alarm rings. |
| `POST /api/timer` | `a` = `start` with `s` 10–5999 · `pause` · `resume` · `cancel` · `stop` (while ringing) · `sound` / `preview` with `i` 0–5 | 400 bad action or value; start is refused while the timer rings. |
| `POST /api/radio` | `a` = `play` · `stop` · `next` · `prev` · `select` with `i` | Ignored while ringing. |
| `POST /api/station/add` | `url` http(s) < 192 chars, `name` (optional) | 409 when 32 stations exist (`stationMax` in state). |
| `POST /api/station/del` | `i` | |
| `POST /api/station/move` | `i` from, `to` index | Reorders; the current station and alarm sounds follow. |
| `POST /api/play` | `url` http(s), 12–400 printable chars; `title` (optional, ≤ 64) | Plays any stream or file; source `URL`. 409 while ringing. |
| `POST /api/volume` | `v` 1–10 | |
| `POST /api/brightness` | `v` 1–5 | |
| `POST /api/theme` | `v` 0–3 | |
| `POST /api/animations` | `v` 0/1 | Animated themes on the clock and the page. |
| `POST /api/minimal` | `v` 0/1 | Minimal clock face (time, date, temperature until tapped). |
| `POST /api/units` | `v` 0 °C, 1 °F | |
| `POST /api/place` | `lat` -90–90, `lon` -180–180, `name` 1–31 chars | Weather location; refetches. |
| `POST /api/dlna` | `v` 0/1 | Off: byebye, `/dlna/*` returns 404, casts stop. |
| `POST /api/name` | `n` 1–24 of `a-z 0-9 -`, not starting or ending with `-` | Renames live (mDNS, DLNA). |
| `POST /api/hook` | `url` http(s) ≤ 200, `on` 0/1; or `a=test` | Returns `{"on","url"}`. Test is 409 when off. |
| `POST /api/agent` | `a=off` to revoke, empty to read | Returns `{"on","fp"}` (certificate SHA-256). Pair only at `https://<name>.local/agent`. |
| `POST /api/sound` | multipart file, MP3/WAV ≤ 4 MB | Custom alarm sound. |
| `POST /api/sound/del` | | Deletes it. |
| `POST /api/voice` | multipart file, MP3/WAV/AAC/M4A/OGG ≤ 1 MB | Plays now. 409 while ringing. |
| `GET /api/voice/last` | | The last voice message file, 404 if none. |
| `POST /api/reboot` | | Restarts about 0.5 s after replying. 409 during a firmware update. |
| `POST /api/screen` | `s` = `clock` · `alarms` · `timer` · `radio` · `settings` | Switches the clock's screen. 400 while ringing. |
| `GET /api/screenshot` | | 24-bit BMP read back from the panel (320×240). 501 on neonclock-40: its SPI panel output can't be read back. |
| `POST /api/ota` | multipart firmware `.bin` | Writes the other slot and restarts. 400 with the reason on a bad image. |
| `POST /mcp` | | 403 on port 80. The hint includes `https://<name>.local/mcp` only if the certificate matches the current name. See [MCP](mcp.md). |

The DLNA endpoints under `/dlna/` are for casting apps; see [casting](casting-and-notifications.md).

## Examples

```sh
clk $CLOCK/api/state | jq '{timer, radio, wx}'
clk -d 'a=start&s=600' $CLOCK/api/timer                  # 10-minute timer
clk -d a=select -d i=2 $CLOCK/api/radio                  # play station 2
clk -d v=6 $CLOCK/api/volume
clk --data-urlencode url=https://example.com/song.mp3 $CLOCK/api/play
REV=$(clk $CLOCK/api/state | jq .alarmRev)
clk -d "rev=$REV&i=-1&h=7&m=15&days=31&on=1&s=-1&g=1" $CLOCK/api/alarm   # weekdays 07:15, gentle
clk -d a=snooze $CLOCK/api/ring
clk -o screen.bmp $CLOCK/api/screenshot
clk -F fw=@.pio/build/ota/firmware.bin $CLOCK/api/ota  # same as: CLOCK_COOKIE=jar pio run -e ota -t upload
```
