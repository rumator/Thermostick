> Historical notes. Use the [current guide](../../FLASH-222.md) for installation. Old images and bench captures are omitted.

# ThermoStick 2.0

## Rychlý start

Otevři START.HTM na disku. Přehled je snímek při připojení. Pro novější soubory disk bezpečně vysuň a krátce klepni na tlačítko bez odpojení kabelu. Snímek obsahuje i historii, proto ho sdílej jen s určenými příjemci.

**Živě** v Chrome nebo Edge umožňuje spojení přes WebHID. Klikni na Připojit a vyber teploměr. Udělený přístup umožňuje stránce zařízení ovládat. Povol ho pouze známé kopii stránky. Graf drží až 300 posledních načtených bodů. Pauza, Start, nastavení UTC a uložení plánu se projeví přímo. Pro přímé uložení profilu otevři Nastavení a zvol Použít nastavení přes HID. Nekombinuj úpravu souborů s přímým ovládáním během stejného připojení. Při chybě verze profilu načti nový snímek.

Pokud prohlížeč HID nepodporuje nebo má přístup zakázaný, můžeš dál používat CONFIG.TXT, TIME.TXT a CSV. Přehled ani otevření samotné stránky nezapne živý přenos. Přímé ovládání plánu, komprese a adaptivního intervalu vyžaduje HID.

## Měření

- Start a konec plánu jsou v UTC. Při ztrátě hodin plán čeká na synchronizaci. Prázdné časy plán vypnou. Pauza má přednost. Nastavení plánu je oddělené od CONFIG.TXT.
- Při změně mezi vzorky o alespoň 1 °C přibude v diagnostice jeden teplotní skok. Volitelný adaptivní interval je na 120 s zkrácen na celou část běžného intervalu děleného pěti plus jednu sekundu. Interval 1 s zůstává stejný. Změny mezi dvěma vzorky nejsou detekovatelné.
- Komprese je volitelná pouze v režimu LOGGER. První údaj stránky je absolutní. Další hodnoty se ukládají v pěticích jako rozdíl od první hodnoty s přesností 0,1 °C. Skok mimo rozsah −1,6 až +1,5 °C zahájí novou stránku. Při výpadku mohou chybět poslední čtyři údaje. Vypnutá komprese ukládá každý vzorek samostatně.
- Maximálně 124 362 pravidelných měření s kompresí nebo 25 662 bez komprese. Pauzy, změny intervalu, připojování a starší stránky kapacitu snižují. Při zaplnění se čeká na vysunutí, pokud by se přepsala data snímku. Čas do zaplnění v diagnostice je orientační.
- Krátké stisky 1–5 ukážou aktuální hodnotu, Lo, Hi, průměr a napájení. PAUS, FULL, UPd a rtc jsou dočasné indikace. Po startu se krátce zobrazí segmenty. Pod 2,2 V se pravidelný zápis zastaví do návratu na 2,4 V. Napětí VDD zahrnuje zátěž měřicího děliče a může pocházet z USB. Výdrž se počítá pouze ze zadané kapacity a skutečně změřeného průměrného proudu.

## Analýza

Shift a tažení myší vybere časový výřez. Menu úseků používá začátky po obnovení měření, změny časové základny a mezery nad 1,5násobek zvoleného intervalu. Úseky sdílejí jednu historii a jeden režim přepisu. Export výřezu je pro další zpracování, pro opětovné načtení používej původní DATA.CSV. Modrá srovnávací řada zarovnává pořadí vzorků. Statistiky, export i histogram se týkají první řady. Denní přehled barevně označuje průměr. MKT je orientační, má stejné váhy pro každý vzorek a ΔH/R = 10 000 K. Při nepravidelném intervalu nemusí odpovídat časově vážené hodnotě. Uživatelské profily se ukládají do místního úložiště prohlížeče, jehož dostupnost pro lokální soubory závisí na prohlížeči.

## English

Open START.HTM from the device. Overview is frozen at mount. Eject and tap to refresh. Live → Connect in Chrome or Edge requests WebHID access, allowing the selected site to control this thermometer. Grant access only to a trusted copy. The chart keeps 300 live points. Use Start, Pause and Set time directly. Settings → Apply settings via HID writes a validated configuration. Do not mix direct changes and file edits during the same mount. Reopen a fresh snapshot after a profile version conflict. Standard CONFIG.TXT and TIME.TXT remain available without HID.

Schedule start and stop use UTC. Clear both fields to disable scheduling. Invalid time inhibits scheduled recording. A manual pause takes precedence. The schedule, adaptive mode and compression are separate from CONFIG.TXT and require HID. A change of at least 1 °C between readings increments the shock counter. Adaptive mode shortens the interval to floor(interval / 5) + 1 second for two minutes.

Optional LOGGER compression packs five offsets per word with a range of −1.6 to +1.5 °C from the page baseline. Larger deviations start a new page. Abrupt power loss can discard four pending readings. The maximum is 124,362 readings versus 25,662 with compression off. Actual capacity depends on variation, interruptions, interval changes, mounts and legacy pages.

Shift-drag selects a range. Run selection uses restart markers, clock changes and gaps over 1.5 times the selected interval. All runs share a single ring. Comparison aligns by sample index. Statistics and export use the primary series. The range CSV is an export, not an import file. Mean kinetic temperature uses equal sample weights and ΔH/R = 10,000 K. Daily colors indicate the mean. Profiles use browser local storage where available.

Diagnostics report resets and counted seconds since backup power loss, writes and erases since startup, and approximate ring passes. These are not physical wear measurements. Low supply suspends regular recording below 2.2 V until 2.4 V. Runtime needs measured average current in µA and capacity in mAh. Actual battery life is unverified.

## Aktualizace / Updates

Při přechodu z verze 1.0 nebo 1.1 ulož kopii souborů z disku. Vytvoř UPDATE.TXT, zkopíruj do kořene a bezpečně vysuň. Do 30 s podrž tlačítko 2 s. Druhá možnost je držet tlačítko při zapnutí. Na TSUPDATE zkopíruj pouze důvěryhodný FIRMWARE.BIN a vysuň. Při výpadku opakuj. Po použití komprese nevracej starší verzi, která nový formát nezná.

Back up files. Enter TSUPDATE by holding the button at power-up or by copying UPDATE.TXT, ejecting and holding for two seconds within 30 seconds. Copy only trusted FIRMWARE.BIN and eject. Retry the same file if interrupted. CRC is not a signature. Do not downgrade after writing compressed pages. The [1.0 map](FLASH-10.md) and [1.1 time tags](FLASH-11.md) still apply. The bootloader is unchanged.

## Implementation and tests

The app starts at 0x08002800. The 53,760-byte payload limit excludes settings and logs. A gzip blob is converted to Base64 on sector reads. The NTC thresholds use adjacent differences. The FAT16 view has two 49-sector tables, root at LBA 99 and 12,288 clusters. The virtual volume size does not represent writable flash. A service page stores the plan, mode bits and clock anchors behind a CRC with a final commit word.

- 1.2 adds segment test, state labels and reset / storage diagnostics.
- 1.3 uses the existing RTC Stop wake, divides HCLK by four during disconnected idle ticks, samples supply with the divider active and suspends normal recording on low voltage.
- 1.4 adds packed log pages, run markers, optional accelerated sampling and scheduled recording.
- 1.5 adds range selection, CSV comparison, daily temperature cells, histogram, MKT, local time, local profiles and dark mode.
- 2.0 exposes a vendor HID interface alongside storage. Lab USB ID CAFE:4075, usage page FF31, usage 1. Reports are 64 bytes, without a report ID. Bytes 0–1 are TS, 2 is command or reply status, 3 is the request token. Little-endian arguments begin at byte 4. Operations 0 to 6 read telemetry, resume, pause, set UTC, set plan, stage config and commit it with CRC and generation checks. See board/hid.inc and src/more.js.

Run python tests/run.py with Python, Node, Arm GNU tools and Unicorn installed. Run tests/browser.py with a Chrome executable path, then board/test_snapshot.py and board/test_live.py with the executable and artifacts/snapshot.htm. The last script mocks the browser HID transport. The host bench separately exercised a physical HID connection through hidapi on Windows. The browser device chooser remains a user action.

This package integrates the milestones in one build. The intermediate numbers are feature groups rather than separate binaries. The final boot image is artifacts/thermostick-20.bin. For USB use artifacts/FIRMWARE.BIN exclusively.
