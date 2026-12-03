# Audio

- MAX98357A on I2S0: BCLK 42, LRC 41, DIN 40. GAIN/SD floating (9 dB, L+R/2 mix), so the same sample is sent on both channels.
- I2S0 is installed by ESP32-audioI2S (see radio.md); tones use legacy `driver/i2s.h` writes at 22050 Hz 16-bit, amplitude up to 30% full scale (volume 10) for the small 4 Ω speaker.
- `audioTone`/`audioSilence` block until queued. No boot beep; the Settings volume +/- plays a preview.
