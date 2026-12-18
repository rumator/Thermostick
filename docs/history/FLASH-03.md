> Historical notes. Use the [current guide](../../FLASH-222.md) for installation. Old images and bench captures are omitted.

# ThermoStick 0.3 · testovací firmware / bench firmware

## Česky

Po startu se na desce s běžícími hodinami RTC zahájí měření po jedné sekundě. Disk THERMOSTICK zobrazí snímek při připojení. Otevři START.HTM a načti DATA.CSV z disku. Další měření probíhá v RAM. Když je displej nastaven trvale, tlačítko pozastaví nebo obnoví záznam. Teplota na LCD se aktualizuje dál.

1. Před úpravou načti do editoru CONFIG.TXT z disku. Výchozí hodnoty samotného editoru 0.2 se od testovacího profilu liší.
2. Ulož nový soubor jako CONFIG.TXT do kořenové složky THERMOSTICK a přepiš předchozí soubor.
3. Ve Windows vysuň disk. Počkej, až zmizí. Tím se zpracuje konfigurace.
4. Krátce stiskni žluté tlačítko pro nový snímek a ověř změny v CONFIG.TXT a STATUS.TXT.

Disk používej pouze pro konfiguraci. Systém podporuje omezený počet změn v jednom připojení. Při chybě zápisu nepokračuj v kopírování dalších souborů. Před resetem si ulož potřebné výsledky do PC.

Firmware zůstává ve FLASH. Záznam a konfigurace jsou v RAM a reset je smaže. Záznam pojme nejvýše 234 pravidelných vzorků. Při zaplnění se v kruhovém režimu uvolní vždy 26 nejstarších vzorků. Čas se čte ze stávajících hodin desky. Testovací sestavení nezavádí RTC po úplné ztrátě napájení. Spotřeba zatím není optimalizována. Pro dlouhodobý provoz na baterii ani pro kalibrovaná měření tato verze není připravená.

## English

The board starts recording once per second using the existing RTC. Open START.HTM and import DATA.CSV from THERMOSTICK. The mounted files are a snapshot. Logging continues in RAM. With the default always-on display the button pauses or resumes logging.

Load the device CONFIG.TXT before editing. The bundled 0.2 editor starts with different defaults. Replace CONFIG.TXT on the drive, eject in Windows and wait for the volume to disappear. Press the yellow button once to publish a new snapshot. Inspect CONFIG.TXT and STATUS.TXT. Only configuration and clock files are supported for import. Save measurements to the PC before reset.

The application survives reset. Settings and logs are volatile. Capacity is 234 regularly spaced samples with 26-sample circular rollover. The board requires an existing RTC and is currently intended for bench operation. No cold RTC setup, battery sleep or calibrated accuracy claim.

## Scope / Rozsah

The device implements temperature acquisition, interval, offset, C/F display, button wake, CSV formatting, stop or circular memory and a volatile clock adjustment. The editor also exposes planned settings. Alarm handling, event history, specialized monitoring modes, automatic resume, complete display scheduling, USB logging policy and power management remain incomplete on this build. The USB identity is for lab use.

## Build and verification

Run python tests/run.py with Arm GNU GCC, Python, Unicorn and Node. The flash target is built by board/flash_build.py. Only artifacts/thermostick-03.bin is intended for STM32L073CZT6 program FLASH at 0x08000000. Do not program USB disk images, SRAM probes or captured memory as firmware. Keep the original board backup separate. The first 46,976 bytes are replaced. The remaining FLASH region and all 6,144 EEPROM bytes were compared with the pre-install backup. Original data may remain outside the application. This update is not a secure erase.

## Windows bench result

Windows mounted the flashed build as THERMOSTICK. START.HTM matched the build asset byte for byte. The first attempt to edit CONFIG.TXT exposed a FAT16 boot flag handling error. The final build accepts the two status bits at offset 37 while rejecting other boot sector edits. A host write and eject changed the name to ThermoStick_Test and the interval to two seconds. A debugger-controlled USB disconnect and reconnect without MCU reset returned generation 1 and 83 real samples. The last ten readings spanned 18 seconds. The LCD controller was active. Visibility of the physical LCD and button-triggered reattachment remain to be checked with the board accessible.
