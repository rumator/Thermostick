# ThermoStick

**A reusable USB temperature logger for the STM32L073CZT6.** Plug it into a computer, open `START.HTM` and inspect the recording, change the settings or read the manual. The page runs offline in Czech and English.

**v2.2.2** · [Česky](README.cs.md) · [User guide](FLASH-222.md#english) · [Installation](docs/INSTALL.md) · [Build and test](docs/BUILD.md) · [Release notes](CHANGELOG.md)

![Offline dashboard showing the interactive chart with synthetic readings](docs/images/overview-en.png)

## First connection

1. Plug in a board running ThermoStick. Open **START.HTM** on the USB drive. The overview shows the data available when the volume mounted.
2. Hover over the chart for individual readings. Zoom and pan to inspect an interval. Keep **DATA.CSV** for analysis and **EVENTS.CSV** for alarm transitions.
3. In **Settings**, download **CONFIG.TXT**, replace the file on the drive and safely eject. A short tap refreshes the drive. Open the new page to verify the profile.
4. For live readings, open **Live → Connect** in Chrome or Edge and select the thermometer. Grant HID access only to a trusted page. Connecting can set the clock.

Windows can initialize a lost clock when it creates its system folder on the drive. Set **UTC_OFFSET** to the host’s current offset, including daylight saving. The first snapshot may still say `REL`. [Clock behavior and LCD messages](FLASH-222.md#automatic-clock-setup-on-windows)

## Choose a mode

| Mode | What happens |
| --- | --- |
| Logger | Record at a chosen interval. Stop when full or overwrite the oldest page. |
| Thermometer | Display the current temperature without keeping a sample log. |
| Monitor | Watch limits and alarm transitions without a continuous sample log. |
| Black box | Retain a rolling history, capture 12 more samples after an alarm, then stop. |

At a one-minute interval, 25,662 uncompressed samples cover about **17 days 19 hours**. Compression can store up to 124,362 regular readings. Gaps, abrupt changes and session boundaries reduce capacity. Power loss may discard up to four buffered compressed readings.

## Pick the right file

| Starting point | Download | Effect |
| --- | --- | --- |
| Existing ThermoStick updater | [FIRMWARE.BIN](artifacts/FIRMWARE.BIN) | Copy to **TSUPDATE** only. Preserves the loader, settings and log. |
| First installation on verified hardware | [ts222-install.hex](artifacts/ts222-install.hex) | Program through SWD. **Replaces firmware and clears the ThermoStick storage areas.** |
| Developer inspecting the flash layout | [thermostick-222.bin](artifacts/thermostick-222.bin) | Loader, application and manifest. Does not initialize log pages. |
| No board | [Offline demo](USB/START.HTM) | Download the raw HTML and open it locally. Sample data only. |

Read [installation and recovery](docs/INSTALL.md) before programming. Check [SHA-256 digests](artifacts/SHA256SUMS) against a trusted copy. The updater checks integrity but does not authenticate the publisher.

## Inside the project

- [Board and memory map](docs/ARCHITECTURE.md) covers the sensor, LCD, clock, flash and USB interfaces.
- [Firmware core](firmware/) contains the recorder, storage, configuration parser and virtual FAT16 disk.
- [Board support](board/) contains startup, updater, drivers and emulator tests.
- [Offline UI](src/) contains the dashboard, configuration schema and bilingual help.
- [Verification record](AUDIT-222.md) distinguishes bench observations from emulation. [Earlier engineering notes](docs/history/) document development.

This is experimental firmware for a specific board. Sensor accuracy, battery life and behavior on other board revisions require independent validation. No calibration certificate is supplied.
