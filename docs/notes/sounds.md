# Alarm sounds

- `Config.alarmSound`: -1 Beep, -2 Chime, -3 Rising, -4 Custom file, >= 0 radio preset index. -1 stays compatible with older configs.
- Premades are synthesized in the audio task (no assets): Beep = 1 kHz double-beep; Chime = 880 Hz + 2nd harmonic, exponential decay every 2 s; Rising = 880 Hz pulses ramping 10% -> 100% of the volume over 30 s.
- Custom: one slot in LittleFS (`/alarm.mp3` or `/alarm.wav`), uploaded from the phone page. Server checks extension, magic bytes (ID3/MP3 frame sync, RIFF/WAVE) and 4 MB max, writes to `/upload.tmp`, then replaces the old file. Looped by the audio task restarting the file (library `setFileLoop` is marked TEST).
- Partition table `partitions.csv`: NVS/app0 offsets unchanged (keeps WiFi creds), 2 x 3 MB app, ~9.9 MB LittleFS (label `spiffs`, formatted on first mount).
- Alarm screen: the sound button cycles Beep -> Chime -> Rising -> Custom (if uploaded) -> stations, previewing each for 8 s.
- Fallback: custom missing -> Beep immediately; file/stream silent for 10 s (corrupt file, dead stream, no WiFi) -> Beep.
- Opening the USB serial port resets the board (USB-JTAG), so serial monitoring always reboots it.
