# Firmware architecture

```mermaid
flowchart LR
  NTC[NTC and ADC] --> Recorder
  RTC[RTC] --> Recorder
  Button --> Recorder
  Recorder --> LCD
  Recorder --> Flash[Flash log and journals]
  Flash --> Disk[Frozen FAT16 snapshot]
  Disk --> PC[USB host]
  PC --> Inbox[Temporary FAT overlay]
  Inbox -->|Windows creation time only| RTC
  PC <-->|HID| Recorder
```

## Target and storage

STM32L073CZT6, Cortex-M0+, 192 KiB program flash and 20 KiB SRAM. Hardware assignments are specific to the tested PCB. See [board observations](history/BOARD-TEST.md) and [sensor conversion](../board/ntc.py). The NTC divider uses PA5 for ADC input and PA3 for excitation. PH0 reads the button. The LCD uses four common lines. The segment mapping lives in [display.c](../firmware/display.c).

| Inclusive flash range | Owner |
| --- | --- |
| 08000000–08002FFF | Fixed stage A and offline recovery for B |
| 08003000–08005E7F | Stage B and offline recovery for the application |
| 08005E80–08005F7F | Unused padding |
| 08005F80–08005FFF | Stage B manifest |
| 08006000–0800FA7F | Application code and vectors |
| 0800FA80–0800FAFF | Image manifest |
| 0800FB00–0800FBFF | Service records and relative-time anchors |
| 0800FC00–0800FDFF | Settings |
| 0800FE00–08016B7F | Compressed application web assets |
| 08016B80–08016BFF | Unused padding |
| 08016C00–080175FF | Reserved, omitted by factory HEX |
| 08017600–08017BFF | Event journal |
| 08017C00–08017FFF | Run state |
| 08018000–0802FFFF | 768 log pages including one spare |

The data EEPROM is separate. The application uses [bounded flash operations](../board/nv.inc). The [bootloader](../board/boot.inc) checks the initial stack pointer, reset vector and CRC before transferring control. An update transports 384 application bytes per 512-byte package record over eight HID reports. The manifest is committed after validation.

## Data flow

[app.inc](../board/app.inc) handles button timing, sampling and the display. [log.c](../firmware/log.c) stores fixed-size pages with sequence numbers and integrity checks. A mount captures a stable view while recording can continue. The ring protects pages still referenced by that snapshot. File deletion affects the virtual disk view. Confirming Clear history in START.HTM schedules erasure on reboot.

[msc.c](../firmware/msc.c) handles mass storage. [inbox.c](../firmware/inbox.c) stages host changes and [disk.c](../firmware/disk.c) renders files on demand. A new Windows system directory can seed a relative clock using the local FAT creation date and either UTC_OFFSET or CET/CEST. A timestamp is not authenticated. Incorrect PC time or offset can skew estimates. The mounted snapshot does not change until remount.

### CSV and time

The application exposes 20,480 virtual clusters with two 81-sector FATs. DATA.CSV starts at cluster 133, EVENTS.CSV at 9900 and START.HTM at 10000. Rows occupy 40 and 48 bytes respectively. The appended UTC column uses YYYY-MM-DD HH:MM:SS. Relative times remain blank until an estimate is available. The original Unix, E and R fields remain authoritative. The offline viewer also imports the old layout.

Schedule flag 4 selects Prague wall time for Windows clock recovery. The [EU rule](https://eur-lex.europa.eu/legal-content/EN/TXT/?uri=CELEX%3A32000L0084) uses the last Sundays of March and October. Skip the missing or repeated 02:xx hour and let HID recover UTC. Existing saved options are preserved. The RTC, plans and stored timestamps stay in UTC.

## Boot policy

Stage A starts the watchdog, validates B and jumps to its reset vector. B validates the app the same way. A exposes only the stage B target. Stage B can program its child code and web sections. The firmware enforces these bounds in software. It does not set hardware write protection. Neither updater can repair stage A.

The SRAM words at 0x20004FE0 and 0x20004FE4 hold separate warm-start counters. A power reset clears them. Each parent stays in recovery after three unconfirmed handoffs. B confirms its own launch before starting the application or after five seconds in its updater. The app confirms startup after roughly ten seconds. These counters detect early crash loops. Later faults or a hang that keeps feeding the watchdog may require manual intervention.

Before START and each 384-byte write the loader uses the factory VREFINT calibration and checks for 2700–3600 mV. This is a conservative project threshold. Calibration reference is documented in the [STM32L073 datasheet](https://www.st.com/resource/en/datasheet/stm32l073v8.pdf). The check is repeated before committing the manifest. Voltage can still collapse during a write.

## HID interface

[hid.inc](../board/hid.inc) and [more.js](../src/more.js) share 64-byte reports. The current development device uses VID/PID CAFE:4075 and usage page FF31. Use appropriately assigned identifiers before distributing hardware.

Bytes 0–1 are ASCII TS, byte 2 carries the operation or response status, byte 3 echoes the request sequence. Arguments are little-endian. Operations 0–7 cover telemetry, start, pause, clock, schedule, profile staging, commit and rollback respectively. Profile writes include a CRC and generation check. The device tag prevents accidental cross-device writes in the UI and is not an authentication mechanism.

Application operations 8 through 12 rename the drive, clear history, reboot to B, restart normally or reboot to A. They require a matching device tag. The last four also require the TSU2 constant. No file on the volume is a command. Browser confirmation protects against accidental clicks. Any trusted HID client with access can issue these commands.

The [updater](../src/update.js) validates TSU3 application and TSB3 loader headers, board, sequence, vectors, padding, payload and whole-image CRC. It opens CAFE:4076 (B) or CAFE:4077 (A) with the same usage page. Each 64-byte loader request and reply ends with CRC32 over bytes 0–59. Operation 16 reads the tag. Operation 17 sets tag, block count, image CRC, board ID, target magic and protocol 0x00030001. Operation 18 carries a 32-bit part index, 48 bytes and the tag. Operation 19 requests a restart after validation. The loader programs one 384-byte block at a time and invalidates the manifest before modifying code. Interruption can require a full retry through its read-only recovery volume. There is no second application slot.

TSB3 has 1–31 blocks. TSU3 has 104–176 blocks. In TSU3 the first 103 blocks hold the code region. The remaining blocks map to the web section after the configuration gap. CRC is computed over the concatenation, including package padding. Replies carry protocol, stage target, VDD, boot lock, flash diagnostic and version at offsets 12, 16, 20, 24, 28 and 32. Codes 1–8 denote packet CRC, device ID, compatibility, sequence, supply, vectors, flash and image CRC. Duplicate payload retries are acknowledged without advancing the index again.

## Limits

RTC time depends on maintained power. The device cannot infer the duration of a complete power loss. Sensor limits depend on the conversion table. Compression buffers samples in RAM. The updater does not verify digital signatures. Read the [release verification notes](../AUDIT-240.md) before relying on a particular behavior.
