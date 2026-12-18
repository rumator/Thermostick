# ThermoStick 2.4 series verification

## One STM32L073 board

The original test board had a ThermoStick v1 update manifest. Migration was authorized with loss of the old history. The SWD fixture was intermittent. CubeProgrammer reported a failed download, so its completion status could not establish success. Independent flash readback matched stage A, B, application code, service/settings and the reserved pages. Eight bytes in the web area read as zero once. Both subsequent targeted reads matched the build, the boot checks passed and the USB page matched the packed build.

The first B transfer passed. The first direct switch to stage A did not enumerate on Windows. The application returned after the timeout. A longer USB detach interval was then added in the application and stage B. The stage A binary did not change. On the assembled logger, the following transfers used native HID with device-tag verification.

| Test | Result |
| --- | --- |
| Corrected application via stage B, PID 4076 | All 1,344 parts acknowledged, final CRC accepted. Sample count increased from 59 before restart to 64 after return. |
| Corrected stage B via stage A, PID 4077 | All 224 parts acknowledged, final CRC accepted. Sample count increased from 67 to 73. |
| Recovery pages | Both were read from the USB volume and matched the generated pages with the expected device tag. |
| Manual recovery | Two long holds and a tap produced USB PIDs 0x4075 -> 0x4076 -> 0x4077 -> 0x4075 on the assembled board. Logging resumed. Both loaders leave the LCD blank. |
| Final snapshot | Checked all 114 CSV records. The initial relative sample survived and all 113 absolute timestamps matched UTC. Chrome opened START.HTM offline directly from the device and reported Boot A/B 3.1/3.1 without page errors. |
| Duplicate reports | Replayed first, last and next block boundary parts without advancing the sequence twice. |
| Power and RTC | Loader reported approximately 3.01 V. The application returned to LOGGER RUN with UTC OK. |

The counter continues after reboot. The logger does not sample while in either updater. A corresponding gap is visible in DATA.CSV. Both stages reported version 3.1. Stage A cannot be replaced by either HID path.

## Emulation and browser coverage

The browser test sends actual reports from the packed page through a simulated HID transport to ARM machine code in Unicorn. Tests cover both targets, retry on a damaged reply, wrong-device selection, offline recovery pages and successful restart requests. The hardware tests used native HID separately. A physical browser chooser and an actual USB transfer were not tested together.

Fault injection stays in emulation. Tests cover out-of-order reports, invalid checksums, power readings outside the accepted range, missing manifest words, startup failure counters, button holds and automatic return. The test suite also covers the application, CSV generation, storage rollover, settings, UTC recovery and the LCD.

## Loader 3.2 LCD follow-up

Stage A 3.1 installed B 3.2 over USB (240 reports). B 3.2 then accepted the unchanged application (1,344 reports). Both sessions committed and the board resumed sampling, from 343 records before the first transfer to 361 after both. The application package SHA-256 stayed unchanged. Identical application pages are skipped. The physical board retained A 3.1, so its screen remains blank in A. Both 3.2 stages passed Chromium and ARM tests including LCD register checks for stage identity, progress, failure and success. At that point A 3.2 had only been tested in emulation.

### Assembled board with both loaders at 3.2

SWD replaced A only (pages 0 through 95). Readback of the first 24 KiB matched both release stages byte for byte. With the battery installed and USB connected, HID entered B, a long press entered A and a tap returned to the application. Both stage pages and both version replies matched. The operator confirmed the expected LCD labels and return to temperature. This test transferred no firmware and did not visually verify progress, success or error screens.

The logger resumed with UTC OK. CSV shows 19:23:04 to 19:23:46 UTC between adjacent samples on 2026-12-18. Live counts progressed from 642 before recovery to 652 after return. VDD was initially 2503 mV, then 3017 mV before entry and 3030 mV after return. This is the MCU supply, not an isolated battery measurement.

## Application 2.4.1

The ARM tests decoded all 768 page counts and checked both Prague transitions in every year from 2001 through 2099 under the current rule. The short press in the boot chain test now uses 100 simulated ticks independent of LCD instruction cost. The assembled device accepted 1,344 HID reports via B 3.2 and restarted with both loaders unchanged. Live telemetry confirmed Prague mode and advancing samples (711 before update, 716 after). Physical appearance of the new screens was not independently checked.

## UI 2.4.2

The offline UI occupies 26,520 of 28,032 web bytes. The standalone page is 64,871 bytes. Browser checks cover theme persistence, graph scale, cursor, zoom, languages and navigation at 360, 768 and 1280 pixels. Snapshot, mock HID, FAT16, ARM application and browser-to-emulator update tests passed. The subsequent USB installation on the assembled board committed 1,384 reports. The original 829 CSV rows were preserved. Profile and events matched byte for byte. Auto-start added two samples before pause was restored. The mount snapshot shows RUN and 830 samples while live HID confirmed 831 and paused. Chrome loaded the page directly from the drive offline and switched language and theme without page errors.

## Guide 2.4.3

The bilingual guide has six groups, expandable topics, lookup tables and accent-insensitive search. Browser tests on the packed snapshot checked both languages, code 9905, button lookup, no matches, reset and the absence of HID jargon in the interface. The protocol is unchanged. The application uses 26,532 of 28,032 web bytes. The standalone page uses 65,427 of 65,536 bytes. FAT16, ARM application, simulated device and browser update checks passed. The shared transfer error text also changed in rebuilt recovery pages. Existing loaders remain compatible.

## Application 2.4.4

An empty settings area now selects Thermometer. Explicit profiles retain their mode. Service word 4 uses 0 for normal operation, 1 for an unfinished erase and 2 for a completed erase awaiting manual start. The latter persists across reset and service updates. It is released by Start or a two-second button hold in a recording mode. The Thermometer display remains live with no stored readings.

ARM tests cover fresh startup, interrupted erase, empty journal and log, reboot with automatic start enabled, USB and button start, and the two unit segments. In ECO with a 60-second interval, three successive simulated seconds toggled only the selected unit without additional ADC data reads. Physical LCD timing and current draw were not measured for this build.

On hardware, an update through stage B returned to live Thermometer mode with all four existing samples intact. SWD migration was also checked by readback. A board with a saved Logger profile retained it until a profile reset over USB. All 24 default settings were then read back and the 66 existing samples remained. The interrupted erase and post-clear start checks above used emulation.

## Limits

This is a development build. No deliberate electrical brownout, power removal during physical flash programming, long-term battery test or calibration test was performed. The firmware does not authenticate packages. Use trusted releases. The fixed first stage has software write bounds and no irreversible option-byte changes. Physical damage, a broken first stage or loss of the USB interface may still require SWD.
