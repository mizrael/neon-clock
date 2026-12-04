# Alarm

- Up to 6 alarms (`AlarmList` in NVS namespace `clock`, key `alarms`, own `version` byte; Config blob untouched). On first boot after the upgrade the old single alarm migrates to slot 0 as an every-day alarm. Config's `alarm*` fields are legacy, kept only so old blobs still load.
- Each alarm: HH:MM, on/off, weekday mask (bit0 = Mon ... bit6 = Sun), sound. Empty mask = one-shot: rings at the next occurrence, then turns itself off (snooze still works).
- `Alarm::due` returns the first due alarm and marks every alarm due in that local minute (DST-safe minute key per slot), so two alarms at the same time ring once. Checked during ringing too: a later alarm restarts the ring with its own sound instead of being skipped. Snooze (9 min) and stop act on the ringing alarm; turning an alarm off or deleting it cancels its snooze.
- Device: bell -> alarm list (HH:MM, day letters or "once", bell toggle; + while < 6; <-). Row -> editor: time +/- (hold repeats only if the press started in the editor), 7 day toggles, sound cycler (8 s preview), trash (tap twice), check = save and switch on.
- Clock face shows the next upcoming alarm (bell + time, weekday if not today), refreshed every minute.
- Volume (1-10) and brightness (1-5) stay in the Config blob.
- Gentle wake-up (per alarm, `AlarmEntry.gentle`, default on for new alarms): volume steps from 1 to the set level over 60 s for any sound, and the ringing screen top shows a sunrise (theme bands brighten, sun rises through the grid) redrawn once a second through the face sprite; Snooze/Stop stay full-contrast. A snooze re-ring fades again.
- Alarm blob is version 2 (adds `gentle`); version-1 blobs migrate on load with gentle off so existing alarms keep sounding as before.
