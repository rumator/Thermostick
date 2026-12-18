> Historical notes. Use the [current guide](../../FLASH-222.md) for installation. Old images and bench captures are omitted.

# ThermoStick 2.2.1 maintenance review

This release addresses the findings in [the 2.2 audit](AUDIT-22.md). The [current guide](FLASH-221.md) supersedes the earlier instructions. Read the protocol, storage layout and build procedure in the earlier audit together with the deltas below.

## Recording state

- A successful correction of a running clock preserves pause state. Initial clock recovery still follows the configured start policy. An actual profile change still starts a fresh session. Applying the same HID profile keeps the generation and avoids the statistics, alarm, post-trigger and pause resets. The USB eject path also accounts for a prior HID commit.
- One sampling gate now covers the display, mount status and HID response. USB logging disabled on an active mount, snapshot protection, a failed sensor, a schedule block, a pause, low supply or a storage fault prevent RUN. An active thermometer or monitor has no history recording indicator. The disk is a snapshot. A sample is due only at the configured interval.
- The telemetry flags word adds bit 5 for blocked sampling, 6 for active monitor and 7 for active thermometer. Older clients do not interpret these bits. Use the supplied START.HTM.

## Device matching and startup

- A snapshot includes a fourteenth diagnostic word. It contains CRC32 over the three STM32L0 UID words. The register offsets follow [ST's STM32L0 HAL implementation](https://github.com/STMicroelectronics/stm32l0xx-hal-driver/blob/master/Src/stm32l0xx_hal.c#L424-L443). The tag permits correlation and can collide. It provides no authentication.
- HID telemetry with operation 0 and x = 1 returns that tag in place of the last sequence word. With x = 0 the original response is unchanged. The page checks the tag before enabling commands, on reconnect and during polling. Standalone pages without a device snapshot require manual device selection. A tag mismatch leaves writes disabled.
- The application bounds clock-ready, clock-switch and watchdog configuration waits. The fault path records stage 0xEF and stops normal execution. This is a diagnostic fail-stop, with no promise of automatic recovery. The factory image also bounds the loader clock waits. USB only replaces the application and manifest. An older loader retains its previous behavior.
- The local label mask table was renamed to avoid shadowing the digit masks.

## Storage and performance

- FAT changes for one sector are rebuilt from its immutable contents on each write. A high bit in the overlay index encodes a contiguous run of free clusters. Entries cannot cross a sector boundary. Both FAT copies read through the same overlay. The 128-change and 17-data-sector limits still apply to fragmented edits. Formatting is unsupported.
- The newest page containing each extreme is tracked. Only eviction of a still-relevant extreme forces a full scan. A per-sector lookup cache reuses a validated page length during CSV rendering. The cache expires at return from the sector read.
- A five-run host comparison under Unicorn read 48 sectors from the same 124,362-sample image, starting at sector 232 with stride 100. Median elapsed time fell from 81.52 ms to 58.87 ms. Both accumulated CRC32 values were 2766137849. Host timings include Python and emulation and cannot predict hardware USB throughput.
- The application occupies 52,851 of 53,760 bytes before update padding, leaving 909 bytes. The web payload is 23,125 bytes. BSS is 16,300 bytes against the 16,640-byte linker cap. The reserved stack area is unchanged. The image uses 138 of 140 records. The linker configuration and storage boundaries are unchanged.

## Verification

Run the build and test commands in [AUDIT-22.md](AUDIT-22.md) with the pinned dependencies. The release target is now thermostick-221. The application uses additional size-oriented GCC options in board/flash_build.py.

The ARM suite covers the original regression cases, large FAT16 deletions and both FAT copies, sensor failures, identical HID commits, clock setting, status gating, tagged replies and missing HSI ready. Stress tests compare incremental bounds with scans on raw and packed rings, including repeated extrema and sequence wrap. Chrome checks cover both languages, all 24 settings, mocked HID access and rejection of a different device. Tests on the prior loader also verified application validation, interrupted update retry and CRC. No deliberate destructive storage tests were performed on the user's unit.

The full-ring regression loaded 987 pages, appended into the spare page and verified that further writes waited while an active host held the snapshot. The first exported sector stayed identical. After USB inactivity, logging resumed.

## Physical bench verification · 2026-12-17

The test unit was updated from 2.0 using the existing USB loader. Readback of FIRMWARE.BIN matched the package SHA-256. The remounted status identified 2.2.1. The original 3,969 rows of DATA.CSV were retained byte for byte. CONFIG.TXT and EVENTS.CSV were identical to the backups. The test added 25 samples. The final snapshot showed 3,994 samples, UTC OK, LOGGER STOP and configuration generation 9.

Live HID polling confirmed increasing counts while running, then a stable count during pause, time synchronization and reapplying the same profile. The profile generation stayed at 9. The on-device page matched the packaged web prefix. A real Chrome WebHID session read the temperature and pause state, observed uptime advance and automatically reconnected after reloading the same page. This only tests permission retention within that session.

Long-term battery life, absolute accuracy, peak stack use, physical deletion of large files and a two-device hardware swap remain separate bench checks. Large-file deletion and a mismatched HID tag were tested in simulation.

## USB package

SHA-256 of artifacts/FIRMWARE.BIN

097c4a66882c9895af1cf05fe76614e074f6d3549dd69ea3a21633c13b4b5b99
