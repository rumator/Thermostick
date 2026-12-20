# Changelog

## 2.5.0-rc5 · Dashboard power selector

- Select Eco, Normal or Performance from Overview. The device saves the power preference independently of the rest of the profile.
- Show the active preference and USB check interval. Reject stale generations and mismatched devices.
- Verify upgrades from 2.4.4 on three boards with loader stages A/B 3.2. Profile, measurement and event files matched byte for byte.

## 2.5.0-rc4 · Automatic USB connection

- Offer USB for a short interval every six offline checks in NORMAL or 30 in ECO. A tap still opens USB immediately.
- Require host traffic before resuming the full active hold. Retain the RC3 temperature lookup.

## 2.5.0-rc3 · Battery operation

- Power down USB during STOP. Drop periodic USB attach attempts. Tap once to connect from ECO or if NORMAL does not detect the computer.
- Use binary search for temperature conversion. See [measurements and test limits](docs/POWER-250.md).

## 2.4.4 · Thermometer startup

- Start in Thermometer mode when no profile is saved. Blink the temperature unit without taking extra readings in ECO.
- Keep recording stopped after clearing history, including across restarts, until the user starts a recording.

## 2.4.3 · Offline guide

- Organize the Czech and English guide into six searchable groups and identify the device as ThermoStick in connection controls.

## 2.4.2 · Dashboard

- Refresh the offline dashboard, chart and navigation in both languages.

## 2.4.1 · LCD and time

- Show local time on seven taps and storage usage to one decimal place on eight taps. Apply the Prague daylight saving option to both LCD time and Windows clock recovery. Keep CSV time in UTC.

## 2.4.0 · Two-stage USB recovery

- Stage A restores stage B from LOADER.BIN. Stage B restores the app from FIRMWARE.BIN.
- Added separate startup counters, long-hold recovery, tap to leave, voltage gating, version negotiation and retry.
- Migration requires SWD once. Export CSV first. The new layout clears logs, events and run state. The migration HEX skips service and settings pages.
- The recording limit is now 19,942 regular samples or up to 96,642 compressed samples.

## 2.3.0 · Development

- Added readable UTC fields to both CSV files and optional Prague summer-time conversion for Windows clock recovery.
- Added seven-tap UTC and eight-tap storage displays, DEVICE.JSON diagnostics and a confirmed HID restart.
- Moved all USB controls to START.HTM over WebHID. File contents no longer trigger commands at eject.
- Added TSU2 firmware selection, direct transfer and offline recovery. Legacy loaders need a one-time SWD migration.
- Verified Chrome reports against emulated ARM code. Physical board validation is pending.

## 2.2.3 · Development

- Display the current operating mode with PROFILE on startup, configuration changes and six taps.
- Show a check for normal samples, a flashing cross during the alarm delay and a steady cross for active or latched alarms.
- [LCD reference](FLASH-223.md#lcd-reference) · [Verification](AUDIT-223.md)

## 2.2.2

- Seed a lost RTC from the Windows system directory creation time with the configured UTC offset.
- Check time on a verified browser HID connection. Correct missing UTC or drift over five seconds when safe for recorded history.
- Explain the LCD symbols, temporary messages and errors 9901–9906 in Czech and English.
- Add Windows directory fixtures and browser clock regression tests.

[Verification](AUDIT-222.md) · [User guide](FLASH-222.md)

## Earlier versions

- [2.2.1](docs/history/FLASH-221.md) · [Audit](docs/history/AUDIT-221.md)
- [2.2](docs/history/FLASH-22.md) · [Audit](docs/history/AUDIT-22.md)
- [2.0](docs/history/FLASH-20.md) · USB updater, WebHID and compression
- [1.1](docs/history/FLASH-11.md) · [1.0](docs/history/FLASH-10.md)
- [0.6](docs/history/FLASH-06.md) · [0.5](docs/history/FLASH-05.md) · [0.4](docs/history/FLASH-04.md) · [0.3](docs/history/FLASH-03.md)

[Early development](docs/history/DEVELOPMENT.md) · [Bench notes](docs/history/BOARD-TEST.md)
