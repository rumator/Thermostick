> Historical notes. Use the [current guide](../../FLASH-222.md) for installation. Old images and bench captures are omitted.

# ThermoStick 2.1 / 2.2 engineering notes

2.1 covers recovery, rollback and fault testing. 2.2 includes these changes and the new UI. Both ship in one image.

## Recovery

- Raw samples have a complemented half-word. A missing or invalid word within a page is omitted. Later valid words retain their physical time offsets. The compressed decoder keeps the valid prefix and resumes at the next valid page. An invalid packed group can conceal the number of skipped samples, so no timestamps are invented. Neither format detects every possible corruption.
- A damaged page or sequence gap puts the log into read-only salvage mode. Export available data first. STORAGE ERROR can also indicate another storage failure. No automatic history erase is performed. When compression is enabled, up to four readings remain volatile.
- Settings use two integrity-checked slots. HID operation 7 takes the expected current generation in little-endian bytes 4–7. A successful restore commits the older valid settings as a fresh generation and applies the same recording transition as a configuration change. Refresh the disk afterwards. A stale or missing previous profile returns 7. A failure during erase or programming can leave a single usable profile.
- The ADC tests inject 0 and 65535 on separate boots followed by a normal input. Both invalid cases return error 4 and record no samples. These tests do not establish temperature accuracy or battery life.

## Test coverage

The deterministic ARM stress harness uses three seeds. Counts include repeated boundaries and successful writes.

| Test | Cases |
|---|---:|
| Circular rollover with limited erase/write budget | 6,912 |
| Reopen compressed storage after appending a sample | 6,144 |
| Restore profile with limited erase/write budget | 288 |
| Single bit flips in newest profile | 420 |
| Maximum compressed snapshot checked through final CSV sector | 124,362 readings |

The emulator interrupts between flash operations. It cannot reproduce voltage decay within an erase, USB host caching or physical wear. Other checks cover corrupted headers, erased gaps, stale generations, time recovery, event CRC, invalid updates, page indexing above 65,535 and offline Chrome layouts. The browser regression suite uses simulated HID reports. Physical checks are recorded separately.

## Reproduce

Install Arm GNU tools, Python with unicorn 2.1.4 and zopfli 0.4.3, Node, pnpm and Playwright for Python. From this directory run the following with a local Chrome executable in CHROME.

```powershell
pnpm install --frozen-lockfile
python tests/run.py
python tests/browser.py $env:CHROME
python board/test_snapshot.py $env:CHROME artifacts/snapshot.htm
python board/test_live.py $env:CHROME artifacts/snapshot.htm
python board/test_panel.py $env:CHROME artifacts/snapshot.htm
```

For an optional interactive hardware check, use python board/webhid_check.py with the Chrome executable and the mounted START.HTM as arguments. Select the device manually. The script reads telemetry, reloads the page and checks automatic reconnection.

## Build

The application occupies 53,097 bytes before record padding. The 10,240-byte loader region matches the archived 2.0 image byte for byte. Terser and Zopfli are build-time dependencies only. The firmware embeds a compressed page and uses a delta-encoded sensor table. USB updates use artifacts/FIRMWARE.BIN. The raw factory image includes the loader and is reserved for SWD.

## USB deletion checks

In Unicorn, simulated FAT16 unlink by marking entries deleted and freeing chains in both FAT copies. On 2.0 and 2.2, deleting each of the five files separately and then all five in a small snapshot returned NO_CHANGE at eject. Regenerating the snapshot restored directory entries and representative sectors of each file. The entire persistent region from 0x0800FB00 to 0x0802FFFF remained byte-identical. No clear request was armed.

A large DATA.CSV (25,662 samples on 2.0 and 124,362 on 2.2) exceeded the 128-entry FAT delta budget. The write failed and eject returned BAD_MEDIA. Regeneration preserved the original log. These are firmware tests, not Windows Explorer automation. A host may refuse deletion of read-only files or report a write/eject failure. Avoid formatting. Save changes separately before attempting any file operations.

## Final review · 2026-12-17

Scope covers the application and loader builds, flash backend, portable recorder, FAT16 and HID paths, web UI, schema generator and tests. The only edited application source is guide text in src/app.js. The compressed payload and derived images were rebuilt. No new behavior was implemented. The review did not flash the physical unit.

### Findings and priorities

| Priority | Observation and evidence | Recommended change and acceptance test |
|---|---|---|
| 1 | board/app.inc, synchronize() assigns paused from AUTO_START after a successful RTC update. In the ARM emulator a paused LOGGER with YES resumed and a running LOGGER with NO stopped. | Preserve explicit pause and run state when synchronizing a valid clock. Test both transitions through HID and TIME.TXT separately from first clock recovery and a finished BLACKBOX. |
| 1 | firmware/recorder.c accepts UNCHANGED as success. board/hid.inc operation 6 then clears session counters and alarms and reapplies AUTO_START. In the emulator the same profile at generation 1 changed pause from 1 to 0 while remaining at generation 1. File import checks generation before applying most runtime changes. | Skip the runtime transition on unchanged settings. Verify pause, alarm, pending post-trigger count, extrema and generation on repeated saves by both routes. |
| 1 | board/app.inc can skip sample_due() for snapshot protection or USB_LOGGING=NO. The HID response and RUN symbol do not report all these gates. A running indication alone cannot confirm a write. | Align existing status indications with actual recording eligibility. Exercise a full ring with USB attached, then eject. Verify the frozen export and sample count together. |
| 2 | src/panel.js uses the current HID generation after the first connection unless snapshot metadata is present. A newly connected device can have the same generation as another device. Only one matching authorized device is required for auto-selection. | Recheck the selected device before writing and invalidate stale drafts when the connected unit changes. Test reconnects with two units and a stale page. |
| 2 | Large file deletion can exhaust the FAT delta table. An eject may fail with BAD_MEDIA. | Avoid tracking changes to chains of immutable generated files if host compatibility tests permit it. Retest both FAT copies, CONFIG replacement, interruption and remount. |
| 2 | firmware/log.c scans all retained samples for extrema on page turnover. A CSV lookup also revalidates the page and decodes groups repeatedly. | Measure worst-case USB sector latency and rollover time on the MCU before optimizing. Prefer sequential decoding within one request and recalculate extrema only when the dropped page could change them. Retain all corruption checks. |
| 3 | board/usb.c has unbounded oscillator waits. board/app.inc has a watchdog configuration wait. firmware/display.c shadows the file-level masks table in ts_label(). | Bound startup waits and test missing clock sources. Rename the local table on the next maintenance pass. |

### Build and verification limits

- The application uses 53,097 of 53,760 bytes, leaving 663 bytes before record padding. The embedded web payload uses 23,571 bytes. Update blocks carry 384 bytes each. The combined image reserves a separate 10,240-byte loader and a 128-byte manifest.
- Static application BSS is 16,276 bytes. The linker caps it at 16,640 bytes, leaving 364 bytes below that cap. The reserved stack interval from 0x20004100 to 0x20004F00 spans 3,584 bytes. Individual non-LTO stack estimates for gather and ts_write were 552 and 544 bytes. These figures do not establish peak stack use. Measure the stack watermark during import and full-history export.
- GCC static analysis with function/data sections and additional shadow diagnostics found one distinct shadowing warning. Release builds use separate optimization and link settings. All 22 Python scripts parsed and the four JavaScript source files passed Node syntax checks.
- All 24 editor keys matched generated firmware IDs, schema entries and the manual in Czech and English. A synthetic browser dataset with 124,362 rows rendered and zoomed to 62,181. Clock-state and repeated-profile observations were separate emulator probes outside the normal passing suite.
- A physical cold-start, a full battery discharge, long-term clock drift, maximum USB latency, stack high-water usage and the physical browser permission flow remain outside this review. A passing simulated power-cut test only covers the tested write boundaries.

### Implementation reference

| Area | Source and behavior |
|---|---|
| Boot and update | board/boot.inc, board/nv.inc and board/boot.ld. Blocks contain a board identifier, sequence, CRC fields and data. A complete image needs valid vectors and CRC. CRC checks integrity only. Updates overwrite the application in place. Keep a known good package to retry after an interruption. |
| Persistence | Service slots at 0x0800FB00 and 0x0800FB80 hold a label, plan, options and 22 epoch offsets. Two 256-byte profile slots begin at 0x0800FC00. Sensor logs use 0x0800FE00–0x08016BFF and 0x08018000–0x0802FFFF. The gap reserves 0x08016C00–0x080175FF, 96 event slots at 0x08017600 and 64 run checkpoints at 0x08017C00. |
| Sampling and power | board/app.inc drives the running device. firmware/recorder.c also contains the portable reference loop. board/rtc.inc manages the clock and wakeup. board/sensor.c uses the table from board/ntc.py. A calibrated chamber and independent reference are needed to measure accuracy. |
| USB disk | firmware/msc.c, disk.c and inbox.c implement transport, snapshot and temporary writes. The production overlay holds 17 data sectors, two root sectors and 128 FAT changes. Transfer only one maintenance command at a time. |
| Browser | src/schema.js defines defaults and validation, src/app.js the chart, files and guide, src/more.js HID, analytics and profiles, src/panel.js the dashboard, setup, permissions and annotations. build.py assembles the desktop page. board/flash_build.py embeds its compressed equivalent. |

### HID reference

A 64-byte request starts with TS, operation and token. Arguments x and y are little-endian words at offsets 4 and 8. Payload begins at 12. The reply returns TS, status, token and fifteen little-endian words. Temperature is signed in tenths of a degree Celsius.

| Operation | Inputs |
|---|---|
| 0 | Read telemetry |
| 1 / 2 | Resume / pause |
| 3 | x = Unix UTC seconds, from 2001 through 2099 |
| 4 | x and y = schedule start and exclusive end in UTC, zero disables a bound. Byte 12 bits 0 and 1 select compression and adaptive sampling. |
| 5 | x = contiguous offset, y = 1 to 52 data bytes, up to 512 total |
| 6 | x = length, y = CRC32, expected profile generation at offset 12 |
| 7 | x = expected current generation for profile rollback |

Reply order is time, temperature, supply mV, stored/logical sample count, flags, profile generation, plan start, plan end, options, uptime, word writes, page erases, temperature jumps, occupied pages and page sequence. Flags 0–4 indicate paused, relative time, emergency voltage, schedule block and diagnostic fault. Bits 8–15 carry sensor status. Bits 16 and above carry active alarm state. Status 0 means success. Status 1 includes synchronization failure or an unknown command, 2 blocked writes, 3 invalid arguments or mode, 4 service storage failure, 5 staged data or version mismatch, 6 profile failure and 7 unavailable or stale rollback.
