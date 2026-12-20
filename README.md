# ThermoStick

**A reusable USB temperature logger for the STM32L073CZT6.** Plug it into a computer, open `START.HTM` and inspect the recording, change the settings or read the manual. The page runs offline in Czech and English.

**v2.5.0-rc5 · [power and USB tests](docs/POWER-250.md)** · [Česky](README.cs.md) · [Installation](docs/INSTALL.md) · [Build and test](docs/BUILD.md) · [Release notes](CHANGELOG.md)

![Offline dashboard showing the interactive chart with synthetic readings](docs/images/overview-en.png)

## Power modes

Choose **Eco** (30-second USB checks), **Normal** (6-second checks) or **Performance** (USB always awake) on Overview. A click saves only the power mode. Tap the device button to wake USB immediately.

## First connection

A fresh installation starts in **Thermometer** mode. The unit blinks once every two seconds while the digits stay visible. To record a history, choose **Logger**. Updates keep your saved profile. After clearing history, start recording manually even if automatic start is enabled.

1. Plug in a board running ThermoStick. Open **START.HTM** on the USB drive. The overview shows the data available when the volume mounted.
2. Hover over the chart for individual readings. Zoom and pan to inspect an interval. Keep **DATA.CSV** for analysis and **EVENTS.CSV** for alarm transitions.
3. In **Settings**, select **Connect ThermoStick** in Chrome or Edge, edit your profile and select **Save to device**. Safely eject and tap to refresh the snapshot. No files need to be written to the drive.
4. For live readings, open **Live → Connect** in Chrome or Edge and select the thermometer. Grant HID access only to a trusted page. Connecting can set the clock.

## Time, buttons and diagnostics

Both CSV files append a human-readable UTC column to the existing data. The first field retains exact Unix seconds or the original session marker. An E marker indicates an estimate. A relative R record has an empty calendar field.

In Live, save the schedule with **Windows RTC + LCD · CET/CEST** enabled for Prague. On new boards this is the default. Older saved schedules retain their previous fixed offset until changed. The setting controls both the LCD clock and recovery of a lost clock from the Windows directory timestamp. When disabled, match UTC_OFFSET to the PC. Browser HID uses UTC directly and the chart can show local PC time.

Tap seven times for local time in HHMM format (or `rtc` if unset). Eight taps show the percentage of log pages in use to one decimal place. In Live, download DEVICE.JSON for diagnostics or confirm a restart. Restart keeps the profile and history.

## Choose a mode

| Mode | What happens |
| --- | --- |
| Logger | Record at a chosen interval. Stop when full or overwrite the oldest page. |
| Thermometer | Display the current temperature without keeping a sample log. |
| Monitor | Watch limits and alarm transitions without a continuous sample log. |
| Black box | Retain a rolling history, capture 12 more samples after an alarm, then stop. |

At a one-minute interval, 19,942 uncompressed samples cover about **13 days 20 hours**. Compression can store up to 96,642 regular readings. Gaps, abrupt changes and session boundaries reduce capacity. Power loss may discard up to four buffered compressed readings.

## Pick the right file

The `240` filenames identify the 2.4 memory layout. The application in these images is **2.5.0-rc5**. Download the files to your computer and use the method below. Never copy a package onto the device volume.

| Starting point | Download | Effect |
| --- | --- | --- |
| ThermoStick 2.4 with stage B | [FIRMWARE.BIN](artifacts/FIRMWARE.BIN) | Choose in Settings on START.HTM. Allow the second HID connection. |
| Update stage B | [LOADER.BIN](artifacts/LOADER.BIN) | Choose in Settings or use START.HTM from stage A. |
| Upgrade from 2.3 or older | [ts240-migrate.hex](artifacts/ts240-migrate.hex) | **Erases recordings, events and run state.** Export both CSVs. SWD page erase preserves the service and profile slots. |
| First installation on verified hardware | [ts240-install.hex](artifacts/ts240-install.hex) | Program through SWD. **Replaces firmware and clears the ThermoStick storage areas.** |
| Developer inspecting the flash layout | [thermostick-240.bin](artifacts/thermostick-240.bin) | Composite image for analysis only. Use an addressed HEX for installation. |
| No board | [Offline demo](USB/START.HTM) | Download the raw HTML and open it locally. Sample data only. |

Read [installation and recovery](docs/INSTALL.md) before programming. Check [SHA-256 digests](artifacts/SHA256SUMS) against a trusted copy. The updater checks integrity but does not authenticate the publisher.

## Inside the project

- [Board and memory map](docs/ARCHITECTURE.md) covers the sensor, LCD, clock, flash and USB interfaces.
- [Firmware core](firmware/) contains the recorder, storage, configuration parser and virtual FAT16 disk.
- [Board support](board/) contains startup, updater, drivers and emulator tests.
- [Offline UI](src/) contains the dashboard, configuration schema and bilingual help.
- [Previous 2.2.3 verification record](AUDIT-223.md) distinguishes bench observations from emulation. [Earlier engineering notes](docs/history/) document development.

This is experimental firmware for a specific board. Sensor accuracy, battery life and behavior on other board revisions require independent validation. No calibration certificate is supplied.
