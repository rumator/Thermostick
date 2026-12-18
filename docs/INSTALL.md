# ThermoStick 2.4.4 · installation and recovery

Both USB update targets have been exercised on one assembled board. For test scope and limitations see the [verification record](../AUDIT-240.md).

## Česky

Bez uloženého profilu se zařízení spustí jako **Teploměr**. Ukazuje teplotu bez ukládání vzorků. Jednotka °C nebo °F při zobrazení teploty sekundu svítí a sekundu nesvítí. Číslice zůstávají viditelné. Uložený profil má přednost.

Po smazání historie zůstane paměť prázdná i po restartu. Pro nový záznam vyberte Záznamník, uložte nastavení a použijte **Živě → Start** nebo podržte tlačítko 2 sekundy a pusťte ho. V režimu Teploměr se záznam nespouští. Po restartu znovu otevřete START.HTM z připojeného disku.

V Chrome nebo Edge otevřete START.HTM přímo z teploměru. V Nastavení vyberte Připojit ThermoStick a potvrďte zařízení. Profil, název disku, hodiny i smazání historie ovládáte přímo na stránce. Před vymazáním exportujte data. Smazání vyžaduje potvrzení na obrazovce a spustí restart. Soubory na disku jsou snímky. Vysunutí a krátké klepnutí obnoví jejich obsah.

**Displej 2.4.4** Po sedmi stiscích se zobrazí místní čas HHMM. Volba CET/CEST v sekci Živě zapne automatické přechody pro Prahu. Jinak platí pevný posun UTC_OFFSET. CSV zůstává v UTC. Osm stisků zobrazí procento obsazených paměťových stránek s jednou desetinnou pozicí bez jednotky teploty.

**Přechod z 2.3 a starších verzí** vyžaduje [ts240-migrate.hex](../artifacts/ts240-migrate.hex) přes SWD. **Historie, události a stav měření se vymažou.** Nejdříve exportujte DATA.CSV a EVENTS.CSV. Mažte jen adresované stránky. Profil i servisní záznamy se zachovají. Soubor install místo migrate vymaže také profil.

**Dva stupně obnovy** umožňují přes START.HTM obnovit nejen aplikaci, ale také její zavaděč. B přijímá FIRMWARE.BIN. A přijímá [LOADER.BIN](../artifacts/LOADER.BIN). V běžící aplikaci držte tlačítko 10 sekund pro vstup do B. Pusťte je a v B přidržte dalších 10 sekund pro vstup do A. Krátkým stiskem se vrátíte, pokud je následující obraz platný. Pauza se nyní přepne až po uvolnění po 2 až necelých 10 sekundách.

**Displej při obnově** od verze zavaděče 3.2 ukazuje `bLdA` nebo `bLdb`. Po zahájení přenosu ukazuje `UPd` a pak procenta dokončených bloků (`U042` znamená 42 %). `donE` a fajfka potvrzují dokončení, `Err` a křížek označují chybu. Při obnově je měření pozastavené. Zavaděč 3.1 nechává LCD prázdný. Aktivní stupeň ověříte v START.HTM na disku TSUPDATE. Změna A vyžaduje SWD.

**Další aktualizace** probíhají v Nastavení. Z PC vyberte důvěryhodný [FIRMWARE.BIN](../artifacts/FIRMWARE.BIN), klikněte na Aktualizovat a potvrďte. Stránku ponechte otevřenou. Po připojení TSUPDATE klikněte na Povolit přenos a v dialogu zvolte aktualizátor. USB neodpojujte. Po restartu otevřete nový START.HTM a ověřte verzi. Při přerušení otevřete START.HTM na TSUPDATE a vyberte balíček znovu. Pokud je aplikace platná, zavaděč se po přibližně 90 sekundách nečinnosti vrátí do aplikace.

## English

Without a saved profile the device starts in **Thermometer** mode. It displays the temperature without storing readings. The °C or °F indicator alternates one second on and one second off while the digits stay visible. A saved profile takes precedence.

After clearing history, storage stays empty across restarts. To log again select Logger, save settings and choose **Live → Start** or hold the button for two seconds and release. Thermometer mode does not record. Reopen START.HTM from the remounted drive after restart.

Open START.HTM from the device in Chrome or Edge. Use Settings → Connect ThermoStick. Save a profile, rename the volume, set UTC or clear history from this page. Export CSV before clearing. Confirmation in the browser triggers a restart and permanent erasure. Safely eject and tap once for fresh snapshots. PROFILE.CFG and STATUS.TXT are reports only. Only grant device access to a trusted page.

Seven taps show local HHMM. Enable CET/CEST in Live for Prague daylight saving time or use the fixed UTC_OFFSET. CSV timestamps stay in UTC. Eight taps show the percentage of occupied log pages with one decimal place and no temperature unit.

### Migrating an existing ThermoStick

Export both CSV files first. For firmware through 2.3 use [ts240-migrate.hex](../artifacts/ts240-migrate.hex) once over SWD. It erases history, events and run state. Page erase preserves 0x0800FB00–0x0800FDFF (service and settings) and 0x08016C00–0x080175FF (reserved). Do not use mass erase. Do not flash the raw composite BIN to migrate.

### Recovery

A ten-second hold from the running app enters stage B. Release and hold for another ten seconds in B to enter A. A short press and release in either updater leaves it when the child image passes checks. Pause/resume now takes effect on release after two to under ten seconds.

Logging pauses during recovery. Loader 3.2 displays `bLdA` or `bLdb`, followed by `UPd` and completed block percentage (e.g. `U042` for 42%). `donE` with a check mark confirms completion. `Err` with a cross signals an error. Loader 3.1 leaves the LCD blank. A 3.1 can install B 3.2 over USB. Replacing A requires SWD. Open START.HTM on TSUPDATE to identify the active stage. Keep USB connected during transfer.

| Page heading | Select on the PC | Target |
| --- | --- | --- |
| ThermoStick B | FIRMWARE.BIN | Application and web assets |
| ThermoStick A | [LOADER.BIN](../artifacts/LOADER.BIN) | Stage B |

If an update is interrupted, reopen START.HTM on TSUPDATE. The loader retries transient report failures twice. For an incomplete image, reselect the entire package. A valid child normally restarts after 90 seconds of inactivity. Three consecutive unconfirmed warm boots keep the parent in recovery. A CRC-valid image that repeatedly crashes can be retried by tapping or replaced. Keep USB powered. A damaged stage A, broken hardware or unreachable USB can still require SWD.

### Updating through START.HTM

1. Verify [checksums](../artifacts/SHA256SUMS) from a trusted source. CRC detects corruption and provides no publisher authentication.
2. Select the local [FIRMWARE.BIN](../artifacts/FIRMWARE.BIN) or LOADER.BIN in Settings. Click Update and confirm. Keep the tab open and USB connected.
3. Wait for TSUPDATE, click Allow transfer and select the updater in the browser dialog. The browser sends the package directly. No copying, button hold or battery removal is required.
4. After the CRC check and restart, reopen START.HTM and verify the version, settings and sample count. If interrupted, open the recovery START.HTM on TSUPDATE and select the entire package again. A valid application starts after approximately 90 seconds of loader inactivity. A damaged loader requires SWD.

## First installation via SWD

Use only the tested STM32L073CZT6 board layout with 192 KiB flash, the matching LCD and analog circuitry. An MCU ID alone does not establish board compatibility. Preserve any original data you need before programming.

1. With power disconnected, identify SWDIO, SWCLK, ground, target voltage reference and NRST using the probe’s own pinout. Use a common ground and a suitable power source. Verify the reset output on clone probes.
2. Connect with STM32CubeProgrammer over SWD. Check the reported 192 KiB flash and device family ID 0x447. If necessary use **Under Reset** with hardware reset.
3. Select [ts240-install.hex](../artifacts/ts240-install.hex). The file supplies its own addresses. Use sector erase for the addressed regions, enable verification and avoid a mass erase. Do not change option bytes.
4. Reset, release NRST, disconnect the probe and attach USB. Verify the version, LCD segment test and a plausible sensor reading. Confirm that the sample count increases when recording is enabled. Check battery-only operation separately.

**Destructive operation.** The HEX replaces the loader, application, profile, journals and logs. It omits the reserved gap and data EEPROM. The raw composite BIN includes placeholders for service and profile slots. Use HEX on the board. A successful programming verify establishes byte equality. Boot and sensor operation need their own checks.

## Troubleshooting

| Symptom | Check |
| --- | --- |
| No drive | Use a data cable, check power, release reset and check whether the updater is active. |
| Blank LCD | Check DISPLAY, tap the button and inspect Live. If only USB works, check battery voltage under load and contacts. |
| REL or rtc | Check CET/CEST or UTC_OFFSET, open Live and refresh the disk snapshot. |
| No new rows | Check pause, alarms, schedule, memory and USB_LOGGING. Remount to refresh the snapshot. |
| Files were deleted | Safely eject and tap to rebuild the volume. Do not format it. |

[Full LCD reference](../FLASH-223.md#lcd-reference)
