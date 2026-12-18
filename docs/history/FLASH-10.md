> Historical notes. Use the [current guide](../../FLASH-222.md) for installation. Old images and bench captures are omitted.

# ThermoStick 1.0

## Česky

Na USB otevři **START.HTM** v aktuálním prohlížeči s podporou DecompressionStream. Snímek zahrnuje nastavení, stav, teploty a události. Funguje i zkopírovaný do počítače bez připojení. Při sdílení stránky předáváš také měření. Když připojený teploměr dál měří, soubory se nemění. Pro nový snímek bezpečně vysuň disk, počkej na zmizení jednotky a krátce klepni na tlačítko.

- LOGGER ukládá pravidelné vzorky. THERMOMETER ukazuje teplotu bez ukládání. MONITOR kontroluje meze a volitelně zapisuje události. BLACKBOX po alarmu přidá 12 vzorků a záznam zmrazí.
- Krátké stisky v rozestupech pod 420 ms ukážou postupně aktuální údaj, minimum, maximum, průměr relace nebo napájení v mV. Počet stisků je 1 až 5. Zobrazení trvá asi pět sekund při povoleném displeji. Po vysunutí první klepnutí obnoví disk. Dvě sekundy podržení přepínají pauzu kromě režimu teploměru a potvrzování údržby.
- V Nastavení stáhni CONFIG.TXT, nahraď jím soubor na disku a bezpečně vysuň. Pro čas použij čerstvý TIME.TXT. Po ztrátě hodin se záznam zastaví do nastavení platného UTC. Při ruční kalibraci použij ustálenou teplotu a známou referenci v °C. Výpočet upraví korekci ve formuláři. Ulož ji přes CONFIG.TXT.
- Přehled přepočítává statistiky podle výřezu. Oranžové části při zapnutých alarmech používají aktuálně zvolené meze. Odhad předpokládá poslední hodnotu do dalšího vzorku, vynechá mezery delší než 1,5násobek intervalu a neaplikuje zpoždění ani hysterezi. Historické alarmy se řídily tehdejším nastavením. Pro PDF zvol Tisk / Uložit PDF a v prohlížeči ulož jako PDF. Události se tisknou všechny.
- ECO využívá hluboký spánek po odpojení. Při skrytém displeji může vynechat pomocná měření mezi vzorky. Watchdog slouží k restartu při zamrznutí. Napětí VDD je orientační, USB ho může ovlivnit. Přeškrtnutá baterie se rozsvítí pod 2,5 V a zhasne od 2,6 V. Hodnota 0 mV značí nedostupný údaj. Přesnost, proud ani výdrž článku nebyly ověřeny.

### Údržba

Vždy kopíruj jediný příkaz z Nastavení do kořene disku pod přesným názvem a bezpečně vysuň. LABEL.TXT přejmenuje disk po novém připojení. Použij 1 až 11 znaků A–Z, číslice, pomlčku nebo podtržítko. TSUPDATE je vyhrazeno.

**CLEAR.TXT nevratně odstraní všechna měření a události.** Nejprve zkopíruj soubory do počítače. Po vysunutí potvrď do 30 sekund podržením tlačítka na dvě sekundy. Nastavení a název zůstanou. Po přerušení se potvrzené mazání při startu dokončí. AUTO_START může okamžitě vytvořit nový záznam.

**Aktualizace přes USB**

1. Zkopíruj UPDATE.TXT, bezpečně vysuň a do 30 sekund podrž tlačítko dvě sekundy. Uvolni ho.
2. Na nový disk TSUPDATE zkopíruj pouze důvěryhodný soubor FIRMWARE.BIN. Vyčkej na dokončení a bezpečně vysuň.
3. Po restartu ověř STATUS.TXT a záznam. Během aktualizace se neměří. Pokud se přenos přeruší, připoj zařízení znovu a opakuj přenos stejného souboru. Při neplatném obrazu se po resetu otevře TSUPDATE. Při zachovaném napájení z baterie může být nutný reset desky. Podržení tlačítka při resetu rovněž otevře TSUPDATE. CRC kontroluje integritu, autorství neověřuje. Automatický návrat na předchozí obraz není k dispozici.

## English

Open **START.HTM** from the USB volume in a recent browser with DecompressionStream. The file embeds settings, status, measurements and events. A saved copy works offline and contains your data. Files are frozen at mount. Eject safely, wait for the volume to disappear and tap to refresh. The editor in USB/ has example data.

LOGGER records periodic readings. THERMOMETER displays without storing. MONITOR checks limits and optionally records events. BLACKBOX freezes after 12 additional readings following an alarm. Memory holds up to 25,662 evenly spaced readings. Pauses and changes of interval reduce capacity. A mounted snapshot can delay circular overwrites.

Tap 1–5 times less than 420 ms apart for current, session minimum, maximum, mean or supply in mV. Hold 2 s to toggle pause outside thermometer mode and maintenance confirmation. Session statistics restart at power-up, configuration changes or 1.5 million samples. VDD is an estimate affected by USB. Low indication below 2.5 V clears at 2.6 V. Zero means unavailable. ECO can skip background conversions with the display hidden. Watchdog runs in the application. Accuracy, battery life and current draw remain unverified.

Save CONFIG.TXT from Settings, replace the drive file and eject safely. Create a fresh TIME.TXT to restore UTC if the clock was lost. Use stable displayed and reference readings in °C for correction, then export CONFIG.TXT. Printing uses the visible graph and all events. Choose Save as PDF in the browser. Orange intervals use current limits, hold each reading to the next sample and exclude gaps above 1.5 times the selected interval. Recorded events use the original delay and hysteresis.

Copy one maintenance file at a time and safely eject. LABEL.TXT uses 1–11 uppercase letters, digits, hyphens or underscores. TSUPDATE is reserved. Back up files first. CLEAR.TXT permanently erases measurements and events after a two-second hold within 30 seconds. A confirmed erase resumes after power loss. Settings survive and auto-start may create a new record immediately.

Copy UPDATE.TXT, eject, hold for two seconds within 30 seconds and release. Copy a trusted FIRMWARE.BIN to TSUPDATE, then eject. Logging stops during updates. Check STATUS.TXT after restart. If interrupted, reconnect and retry the same file. A battery-powered board may require a reset. An invalid application or a button held during reset enters TSUPDATE. CRC detects corruption without authenticating the publisher. There is no rollback image.

## Build and verification

Run python build.py then python board/flash_build.py with Python 3, Node and Arm GNU tools. Run python tests/run.py with Unicorn, then tests/browser.py with Playwright and a Chromium executable path. Run board/test_snapshot.py with the browser path and artifacts/snapshot.htm. The generated snapshot uses simulated readings.

| Address range | Contents |
| --- | --- |
| 08000000–080027FF | USB updater, separate from application writes |
| 08002800–0800FA7F | Application, up to 140 blocks of 384 bytes |
| 0800FA80–0800FAFF | Length in blocks, CRC32 and commit marker |
| 0800FB00–0800FBFF | Two service journal pages |
| 0800FC00–0800FDFF | Settings |
| 0800FE00–08016BFF and 08018000–0802FFFF | Sample log |
| 08016C00–080175FF | Reserved |
| 08017600–08017FFF | Events and run state |

First installation on this board uses artifacts/thermostick-10.bin at 0x08000000 via SWD after backup. Erase only the covered pages. The USB package uses separate 512-byte records with a board identifier, block number, total count, header and payload CRCs and whole-image CRC. It cannot replace the updater. Half-page writes execute from SRAM following [ST's programming sequence](https://raw.githubusercontent.com/STMicroelectronics/stm32l0xx-hal-driver/master/Src/stm32l0xx_hal_flash_ramfunc.c). USB identifiers are for bench testing.

The first word-at-a-time transfer exceeded the Windows timeout. Two subsequent transfers using SRAM bursts completed in 4.5 and 4.1 s. The command was accepted on hardware. SWD set the RAM request in place of a physical hold. Flash readback matched the combined image. Existing 1,192 samples, settings and EEPROM survived. The longest test gap was 136 s. Emulator tests covered taps, service commands, interrupted erase and updater retry. No destructive erase or physical brownout was tested on this board.
