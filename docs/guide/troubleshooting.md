# Troubleshooting

## White screen, clock not on WiFi

The chip is stuck in its ROM loader, usually after a USB serial monitor opened the port.

1. Unplug any serial monitor.
2. Press **RST** once. If the clock comes back, done.
3. If not, flash over USB in download mode: hold **BOOT**, tap **RST**, release **BOOT**, then run `pio run -e esp32-s3-n16r8 -t upload`. Tap **RST** afterwards; the board doesn't leave download mode on its own.

Avoid opening the serial port on a running clock; use `GET /api/state` to check it instead.

## .local name does not open

- Some browsers (notably Microsoft Edge on some setups) and some Android versions don't resolve `.local`.
- Use the router name instead, usually `http://<name>.lan` or `http://<name>.home`, or the IP shown on the clock (gear → second row).
- After a rename, other devices may keep using the old name for about two minutes.

## No sound

- Check the volume (clock Settings) and that nothing is paused.
- Amp wiring: MAX98357A **VCC** to 5V, **GND**, **DIN** GPIO 40, **BCLK** 42, **LRC** 41. **SD** must be left unconnected or tied high; pulled low it mutes the amp.
- A station that fails to connect falls back to a beep for alarms. Try another station or the ▶ preview.
- Voice messages from iPhone Voice Memos set to Lossless don't play; switch Voice Memos to Compressed.

## Weather is grey or missing

- Grey with "Nh old" means the last refresh failed; it retries every 2 minutes and keeps the last value.
- Missing: set a city in web Settings → City.
- No refresh happens while an alarm or timer rings.

## Webhook doesn't arrive

- Settings → Webhook: the switch must be on; ▶ sends a test. A 409 "Webhook is off" means the switch is off.
- The URL must start with `http://` or `https://`; https needs a public certificate (self-signed servers aren't trusted).
- Test the receiver from a computer: `curl -d '{}' <url>`.

## Firmware update went back to the old version

That's the automatic rollback: a new build has to run for 30 s with WiFi before it's kept. If it crashes or reboots before then, the clock returns to the previous build (a build that never gets WiFi rolls back on its next restart). Check which one runs with `GET /api/state` (`version`, `fw`, `slot`) or the Firmware row in device Settings, fix the build, and upload again.

## Forgot the PIN

On the clock: gear → the reset button next to the PIN sets it to `0000`.
