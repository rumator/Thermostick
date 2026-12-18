> Historical notes. Use the [current guide](../../FLASH-222.md) for installation. Old images and bench captures are omitted.

# ThermoStick · first physical SRAM test

ST-LINK V2 reported target ID 0x447, Rev Z and 192 KiB FLASH. A manual NRST pulse allowed the initial connection. The target was running a modified test image. Both nonvolatile areas were backed up before loading the probe. No captured memory or identifying device data is included in this package.

The program runs from 0x20000000 and places seven 32-bit diagnostic words at 0x20004F00. Stage E2 occurred with FCR synchronization pending. With the PWR clock and PWR_CR.DBP enabled during initialization the synchronization and ready flags appeared. Clearing DBP before the first transfer left UDR pending (E3). Keeping it set through the transfer reached stage 2, LCD_SR 0x3B. This is an observation on the test board, not a general statement about all STM32L0 devices.

The automatic diagnostic leaves DBP enabled for repeated refreshes. It reads the RTC and changes the test pattern every two observed seconds. It never sets the RTC. The temperature pattern is a fixed test vector. This is a short bench test, not a battery-powered operating mode. Reset ends the probe and restarts the installed firmware.

| Pattern | COM0 | COM1 | COM2 | COM3 |
|---|---|---|---|---|
| 24.9 °C and Run | 7441 | 7C00 | D040 | 3040 |
| 1234 | 5C60 | 7400 | 5060 | 0840 |

Both rows were read back on the live board. Automatic refreshes increment the update count independently of PH0. The PH0 edge count is the fifth report word. FLASH and EEPROM were read back after loading the automatic test and both SHA-256 values matched the pre-test backups.

## Button and sensor tests

A press and release of the yellow button changed the PH0 transition counter from zero to two. The final input level was low. The user observed a blinking Run annunciator. The full digit map still needs a visual segment sweep.

The sensor build uses PA5 (ADC channel 5) with PA3 low during acquisition. On the bench the first raw reading was 22408 and the LCD and debugger both showed 24.1 C. Warming the board's sensor raised the measured peak to 24.9 C. The conversion assumes a 20 kOhm divider and the polynomial in board/ntc.py. The generated table covers -50.0 to +100.0 C. These are software limits. A reference thermometer is required for calibration.

Build and emulate from the project directory with Python, Arm GCC and Unicorn.

    python board/build.py --sensor
    python tests/probe.py --sensor

Omit --sensor for the separate pattern probe. Both require a running RTC source on the board. The sensor probe samples on each observed RTC second change. The display reports 9901 for calibration timeout, 9902 for ADC readiness timeout, 9903 for conversion timeout and 9904 for an invalid reading. Invalid readings are excluded from history.

The sensor build extends the first seven diagnostic words at 0x20004F00 with raw ADC, signed tenths Celsius, ADC status, attempts, signed minimum and maximum, log status and stored count. Zero indicates success for both statuses. The first seven fields are signature, stage, clock, button, edges, LCD updates and LCD status. Button edge tracking runs only in the pattern probe.

## Volatile history

The sensor build uses firmware/log.c with a RAM backend at 0x20003000. Each 128-byte page holds 26 samples with a CRC32-protected header and complementary halfwords per sample. With one spare page, capacity is 806 consecutive valid samples. Relative time counts observed RTC ticks from zero. Gaps during debugger halts cannot be reconstructed. This bench probe polls continuously and does not implement sleep or persistent storage.

The first capture in artifacts/history.bin spans two pages and contains 30 consecutive readings from 24.8 to 24.6 C. The export rejected eight individual bit flips tested in headers and samples. To reproduce the Czech CSV from an offline 4096-byte snapshot, run

    python board/export.py artifacts/history.bin artifacts/history.csv

The snapshot was collected over SWD. See below for the separate USB test. Reset ends the bench program and loses volatile history.

## USB mass storage on Windows

Run python board/usb_build.py and python board/test_usb.py from the project directory. The latter runs the ARM binary in Unicorn. The USB probe is a standalone SRAM image at 0x20000000. It polls the peripheral, uses a temporary lab VID/PID and requires an existing RTC tick. It has no battery sleep or unplug shutdown. Eject before reset. Never install this image in FLASH.

The probe captures up to eight samples on RTC second transitions before connecting. The first interval may be shorter than a second. It publishes a frozen FAT16 snapshot via the full-speed USB controller. Windows mounted THERMOSTICK as E on this PC and reported a read-only disk. The drive letter may vary.

* README.TXT gives a bilingual summary.
* DATA.CSV contains the earlier 30-sample capture. The host SHA-256 matched artifacts/history.csv.
* NOW.CSV contains new measurements in relative seconds. Blank values indicate failed conversions. All eight values were 23.9 C during this test. The host copy is artifacts/usb-now.csv.

The second enumeration recorded a stalled device qualifier request (0x06008006). This full-speed prototype has no high-speed configuration. The first build counted two stalls without recording their request codes. File reads succeeded. The USB test does not serve the full HTML editor or accept configuration writes.

Two nonvolatile readbacks during USB operation matched each other. Relative to the earlier pre-restart sensor test, 34 FLASH bytes differed within offsets 0x91EC to 0x9217 and five EEPROM bytes at 0x789 and 0x87C to 0x87F. The installed firmware ran between tests. Attribution is unverified. No restoration was attempted. Memory dumps are excluded.
