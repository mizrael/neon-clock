# Audio

- MAX98357A: BCLK 42, LRC 41, DIN 40 (`board::I2S_*`). GAIN/SD floating (9 dB, L+R/2 mix), so the same sample is sent on both channels.
- ESP32-audioI2S owns I2S0. Tones and synthesized alarms use I2S1 (22050 Hz, 16-bit stereo, up to 30% amplitude). `routeAudio()` switches the amp pins between them without reconfiguring the library's channel.
- `audioTone`/`audioSilence` block until queued. No boot beep; the Settings volume +/- plays a preview.
- neonclock-40: two MAX98357A on the same BCLK/LRC/DIN; left amp SD to VIN, right amp SD via 620 kΩ to VIN, or 390 kΩ if the breakout lacks the 1 MΩ pull-up (see [guide](../guide/neonclock-40.md#stereo-amps)). Both keep SD inside the guaranteed 0.825–1.245 V right window across supply and pull-down tolerance; one value can't cover both breakout variants. No firmware change: ESP32-audioI2S outputs stereo (`forceMono` off), tones already write L=R.
- neonclock-40 mic: INMP441 on I2S1 RX with its own SCK/WS/SD pins, 16 kHz, 32-bit left slot. I2S0 TX belongs to ESP32-audioI2S (its rate follows each stream) and I2S1 TX to tones; on the S3, TX and RX allocated separately have independent clocks, so the mic keeps 16 kHz while audio changes rate or idles. Sharing the amp's BCLK/LRC would tie the mic to the playback rate and stop it when audio idles.
- `mic.cpp` reads 100 ms blocks into a PSRAM buffer and reports RMS dBFS as `mic` in `/api/state`. Speech-to-text (Casona) is not wired yet.
