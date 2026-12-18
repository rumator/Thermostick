# Installation and recovery

[Český návod](../FLASH-222.md) · [English guide](../FLASH-222.md#english) · [Checksums](../artifacts/SHA256SUMS)

## USB update

1. Copy the CSV and text files you need to the PC. Note whether recording is paused. Restart behavior follows the profile, including AUTO_START and RESUME.
2. In START.HTM generate UPDATE.TXT, or create a plain ASCII file named `UPDATE.TXT` containing only `USB-UPDATER`. Copy it to the normal drive without other pending edits. Safely eject.
3. Within 30 seconds hold the yellow button for 2–3 seconds and release. A tap cancels. Alternatively hold the button during a full power-up. Unplugging USB alone may leave a battery-powered device running.
4. Wait for **TSUPDATE**. Copy only [FIRMWARE.BIN](../artifacts/FIRMWARE.BIN) to its root. Safely eject and leave power connected until the normal drive returns.
5. Check the first line of STATUS.TXT for **ThermoStick 2.2.2**. Reopen START.HTM and verify the clock, recording state and sample count.

If transfer is interrupted, reconnect and retry the complete package. Unchanged flash pages are skipped. The updater does not replace itself. If the loader is damaged, recovery requires SWD.

## First installation via SWD

Use only the tested STM32L073CZT6 board layout with 192 KiB flash, the matching LCD and analog circuitry. An MCU ID alone does not establish board compatibility. Preserve any original data you need before programming.

1. With power disconnected, identify SWDIO, SWCLK, ground, target voltage reference and NRST using the probe’s own pinout. Use a common ground and a suitable power source. Verify the reset output on clone probes.
2. Connect with STM32CubeProgrammer over SWD. Check the reported 192 KiB flash and device family ID 0x447. If necessary use **Under Reset** with hardware reset.
3. Select [ts222-install.hex](../artifacts/ts222-install.hex). The file supplies its own addresses. Use sector erase for the addressed regions, enable verification and avoid a mass erase. Do not change option bytes.
4. Reset, release NRST, disconnect the probe and attach USB. Verify the version, LCD segment test and a plausible sensor reading. Confirm that the sample count increases when recording is enabled. Check battery-only operation separately.

**Destructive operation.** The HEX replaces the loader, application, profile, journals and logs. It omits the reserved gap and data EEPROM. The raw BIN starts at 0x08000000 and covers code and manifest only. A successful programming verify establishes byte equality. Boot and sensor operation need their own checks.

## Troubleshooting

| Symptom | Check |
| --- | --- |
| No drive | Use a data cable, check power, release reset and check whether the updater is active. |
| Blank LCD | Check DISPLAY, tap the button and inspect Live. If only USB works, check battery voltage under load and contacts. |
| REL or rtc | Check UTC_OFFSET, open Live and refresh the disk snapshot. |
| No new rows | Check pause, alarms, schedule, memory and USB_LOGGING. Remount to refresh the snapshot. |
| Files were deleted | Safely eject and tap to rebuild the volume. Do not format it. |

[Full LCD reference](../FLASH-222.md#lcd-reference)
