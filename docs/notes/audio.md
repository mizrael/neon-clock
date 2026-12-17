# Audio

- MAX98357A: BCLK 42, LRC 41, DIN 40 (`board::I2S_*`). GAIN/SD floating (9 dB, L+R/2 mix), so the same sample is sent on both channels.
- ESP32-audioI2S owns I2S0. Tones and synthesized alarms use I2S1 (22050 Hz, 16-bit stereo, up to 30% amplitude). `routeAudio()` switches the amp pins between them without reconfiguring the library's channel.
- `audioTone`/`audioSilence` block until queued. No boot beep; the Settings volume +/- plays a preview.
