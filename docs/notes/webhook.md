# Webhooks

- One URL (`hook/url`, max 200 chars, http or https) with an on switch in NVS namespace `hook`; set from web Settings or `POST /api/hook url=&on=0|1`, `a=test` sends a test event. Not in `/api/state`, never logged (an ntfy topic in the URL is effectively a password).
- Events: `alarm_ringing` (detail HH:MM), `alarm_stopped` (device, remote, timeout), `alarm_snoozed`, `timer_done`, `radio_started` (station), `radio_stopped` (stopped, alarm, timer, cast, url, preview, voice), `test`. Body `{"event","time","detail"}` with ISO local time; headers `Title: Neon Clock: <event>` and `Tags: alarm_clock` so ntfy renders a proper notification.
- Events go into a 6-slot queue; a short-lived task (core 0, priority 1) posts them with 4 s connect/read timeouts and exits, so no permanent stack. It waits while the weather TLS fetch runs (and weather waits for it), and while free internal heap is under 60 KB; events older than 60 s are dropped.
- HTTPS uses the core's built-in Mozilla CA bundle (`useBuiltinCACertBundle()`, about 70 KB flash), updated with each ESP-IDF release, so no bundle lives in the repo.
