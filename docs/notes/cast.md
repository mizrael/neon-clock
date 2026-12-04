# Casting (DLNA)

- Minimal in-house UPnP MediaRenderer "Neon Clock" (`src/dlna.cpp`): SSDP on 239.255.255.250:1900 (M-SEARCH replies + NOTIFY alive every 60 s), description/SCPD and SOAP control on the existing port-80 WebServer under `/dlna/`. arduino-dlna was skipped (~750 KB source, own HTTP stack).
- AVTransport: SetAVTransportURI (title/artist from DIDL), Play, Pause, Stop, GetTransportInfo, GetPositionInfo, GetMediaInfo, GetTransportSettings, GetCurrentTransportActions. RenderingControl Get/SetVolume maps 0-100 <-> clock volume 1-10 (both ways; SetMute 1 pauses). ConnectionManager GetProtocolInfo advertises mp3/aac(ADTS)/flac/wav/ogg; M4A is left out because ESP32-audioI2S 3.0.12 mis-decodes AAC-in-MP4 (stops after ~1 s), so apps should pick another format or transcode.
- No GENA eventing (SUBSCRIBE not handled): control points poll Get*Info. End of track = decoder stopped running for 1.5 s after playback started (8 s if the position is still short of the known duration, ; 10 s for live streams with no duration, which reconnect briefly) -> STOPPED, so queues advance; no start within 15 s -> STOPPED.
- Verified over HTTP: MP3, WAV, FLAC files and live MP3 streams play to the end. M4A fails (library limitation).
- Priority: alarm refuses/stops casts; radio and casts replace each other; a voice message pauses the cast and replays its URL afterwards (files restart from the beginning).
- Security: LAN-open like any speaker; the web PIN doesn't apply to UPnP. Anyone on the LAN can cast or change volume.
- AirPlay not implemented: every working ESP32 RAOP receiver (rbouteiller/airplay-esp32 IDF 6.1+, esp-airsync, squeezelite-esp32) is a standalone ESP-IDF firmware that owns I2S; none fits this Arduino 2.0.17 / IDF 4.4 build.
