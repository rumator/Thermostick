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
  PC --> Inbox[Staged file writes]
  Inbox --> Recorder
  PC <-->|HID| Recorder
```

## Target and storage

STM32L073CZT6, Cortex-M0+, 192 KiB program flash and 20 KiB SRAM. Hardware assignments are specific to the tested PCB. See [board observations](history/BOARD-TEST.md) and [sensor conversion](../board/ntc.py). The NTC divider uses PA5 for ADC input and PA3 for excitation. PH0 reads the button. The LCD uses four common lines. The segment mapping lives in [display.c](../firmware/display.c).

| Inclusive flash range | Owner |
| --- | --- |
| 08000000–080027FF | USB updater and boot vectors |
| 08002800–0800FA7F | Application and compressed HTML |
| 0800FA80–0800FAFF | Image manifest |
| 0800FB00–0800FBFF | Service records and relative-time anchors |
| 0800FC00–0800FDFF | Settings |
| 0800FE00–08016BFF | First sample area |
| 08016C00–080175FF | Reserved, omitted by factory HEX |
| 08017600–08017BFF | Event journal |
| 08017C00–08017FFF | Run state |
| 08018000–0802FFFF | Second sample area |

The data EEPROM is separate. The application uses [bounded flash operations](../board/nv.inc). The [bootloader](../board/boot.inc) checks the initial stack pointer, reset vector and CRC before transferring control. An update transports 384 application bytes per 512-byte block. The manifest is committed after validation.

## Data flow

[app.inc](../board/app.inc) handles button timing, sampling and the display. [log.c](../firmware/log.c) stores fixed-size pages with sequence numbers and integrity checks. A mount captures a stable view while recording can continue. The ring protects pages still referenced by that snapshot. File deletion affects the virtual disk view. A confirmed CLEAR.TXT command erases history.

[msc.c](../firmware/msc.c) handles mass storage. [inbox.c](../firmware/inbox.c) stages host changes and [disk.c](../firmware/disk.c) renders files on demand. A new Windows system directory can seed a relative clock using the local FAT creation date and UTC_OFFSET. A timestamp is not authenticated. Incorrect PC time or offset can skew estimates. The mounted snapshot does not change until remount.

## HID interface

[hid.inc](../board/hid.inc) and [more.js](../src/more.js) share 64-byte reports. The current development device uses VID/PID CAFE:4075 and usage page FF31. Use appropriately assigned identifiers before distributing hardware.

Bytes 0–1 are ASCII TS, byte 2 carries the operation or response status, byte 3 echoes the request sequence. Arguments are little-endian. Operations 0–7 cover telemetry, start, pause, clock, schedule, profile staging, commit and rollback respectively. Profile writes include a CRC and generation check. The device tag prevents accidental cross-device writes in the UI and is not an authentication mechanism.

## Limits

RTC time depends on maintained power. The device cannot infer the duration of a complete power loss. Sensor limits depend on the conversion table. Compression buffers samples in RAM. The updater does not verify digital signatures. Read the [release verification notes](../AUDIT-222.md) before relying on a particular behavior.
