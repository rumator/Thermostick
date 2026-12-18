> Historical notes. Use the [current guide](../../FLASH-222.md) for installation. Old images and bench captures are omitted.

# ThermoStick 2.2.1

## Česky

Opravné vydání pro ThermoStick. Pro zařízení s aktualizátorem ThermoStick použijte pouze FIRMWARE.BIN. Předem zkopírujte DATA.CSV, EVENTS.CSV, STATUS.TXT a CONFIG.TXT. Po spuštění aktualizátoru zkopírujte soubor do kořene TSUPDATE a bezpečně vysuňte. Během zápisu ponechte napájení připojené. Po návratu disku zkontrolujte první řádek STATUS.TXT a stav hodin. [Postup vstupu do aktualizátoru a původní funkce](FLASH-20.md).

1. Otevřete START.HTM z připojeného disku. Rychlé nastavení provede volbou názvu, režimu a alarmů. Pokročilé nastavení zobrazí i další platné volby. Připravte CONFIG.TXT a zkopírujte jej na disk, nebo použijte přímé uložení přes HID.
2. V Chromu nebo Edge zvolte Živě → Připojit. Stránka se pokusí obnovit spojení, pokud prohlížeč povolí právě jeden odpovídající přístroj. Po ztrátě hodin zvolte Nastavit čas. Displej na stránce ukazuje teplotu v °C z HID. Napětí je napájení procesoru, z údaje nelze určit procento nabití článku. Ukazatel paměti počítá obsazené stránky.
3. Graf a soubory zachycují stav při připojení. Pro nový snímek disk bezpečně vysuňte, krátce stiskněte tlačítko a otevřete nový START.HTM. Pro živou hodnotu sledujte panel USB. Celoobrazovkový graf zavřete klávesou Esc. Název a popis úseku se ukládají jen v místním úložišti prohlížeče podle názvu ze snímku a začátku úseku. Nejsou součástí CSV. Změna cesty nebo oprava času může změnit jejich dostupnost.
4. Živě → Obnovit předchozí konfiguraci vyžaduje dvě různé platné verze profilu. Ovlivňuje režim a automatické spuštění měření. Časy plánu, komprese, historie a firmware zůstávají zachovány. Po obnově načtěte nový snímek. Kód 7 znamená, že předchozí profil není dostupný nebo máte starý snímek.
5. SENSOR ERROR znamená neplatný údaj čidla. Při STORAGE ERROR zazálohujte čitelné soubory a před dalším měřením ověřte paměť. Obnova z poškozených dat nemusí vrátit všechny hodnoty.

### Žluté tlačítko

Krátce stiskněte žluté tlačítko. Mezi stisky nechte méně než 0,42 s. Volba platí asi 7 s. Statistiky vyžadují naměřené hodnoty.

- **1×** Aktuální teplota
- **2×** Minimum od začátku měření
- **3×** Maximum od začátku měření
- **4×** Průměr od začátku měření
- **5×** Napájecí napětí v mV. Při připojení může pocházet z USB.

Krátký stisk také potvrdí odeznělý alarm. Po bezpečném vysunutí disku první krátký stisk obnoví USB soubory. Znovu otevřete START.HTM.

Podržení 2 s pozastaví nebo obnoví záznam, pokud to stav zařízení dovoluje. V režimu Teploměr se pauza nepoužívá.

Pozor! Po vysunutí s platným CLEAR.TXT nebo UPDATE.TXT potvrdí podržení 2 s během následujících 30 s smazání historie nebo aktualizaci. Pro zrušení krátce stiskněte. Při zapnutí s drženým tlačítkem se spustí aktualizátor TSUPDATE.

### Smazání souborů z USB

USB disk zobrazuje kopii dat. Smazání souborů z disku nevymaže měření ani nastavení. Po bezpečném vysunutí a krátkém stisku se soubory vytvoří znovu. Při chybě zápisu nepokračujte v úpravách a po odpojení znovu načtěte snímek. Disk neformátujte. Historii lze nevratně vymazat příkazem CLEAR.TXT a potvrzením tlačítkem.

### Omezení verze 2.2.1

- Seřízení funkčních hodin zachová běh nebo pauzu. Totéž platí pro opětovné odeslání stejného profilu přes HID. Při prvním zprovoznění hodin nebo změně profilu se může uplatnit AUTO_START. Plán, nedostupné čidlo, ochrana paměti a nízké napětí mají přednost.
- Používejte START.HTM z připojeného zařízení. Pokud se identifikátor ve snímku neshoduje s odpovědí HID, stránka spojení odmítne. Samostatnou ukázku je nutné připojit ručně. Po změně teploměru zavřete starou stránku a otevřete novou.
- RUN označuje aktivní záznam do historie, STOP blokaci a PAUSE ruční pauzu. Teploměr a hlídání mezí mají při aktivitě ve STATUS.TXT označení LIVE. Displej v těchto dvou režimech nezobrazuje RUN. Hodnoty z disku platí k okamžiku připojení.
- Čas plánu a záznamů je v UTC. UTC_OFFSET se ukládá do profilu. Přepnutí grafu na místní čas používá časové pásmo počítače. Čas bez synchronizace má v CSV předponu R, zpětně odhadnutý čas E. Paměť uchová časové posuny posledních 22 relativních relací.
- NORMAL zapíná při aktivní komunikaci s PC displej trvale. ECO respektuje zvolené nastavení displeje. PERFORMANCE nepoužívá hluboký spánek. DISPLAY_INTERVAL určuje střídání teploty, minima a maxima. V režimu USB_LOGGING=NO se po vysunutí může měření obnovit i se zasunutým kabelem. Ověřte přírůstek vzorků během jednoho intervalu.
- Při nastavení STOP se záznam po zaplnění zastaví. CIRCULAR nahrazuje celou nejstarší stránku. Obsahuje až 26 běžných nebo 126 komprimovaných vzorků. Pokud by zápis přepsal připojený snímek, může čekat na vysunutí disku.
- Dolní a horní mez musí být od sebe dál než dvojnásobek hystereze. Pole a desetinná místa nesmějí mít zároveň oddělovač čárku. Neaktivní nastavení přejdou při exportu na výchozí nebo pevné hodnoty daného režimu. CONFIG.TXT má limit 8 KiB. Přes HID se odesílá zkrácený profil do 512 bajtů.
- Údaje z porovnání jsou zarovnané podle pořadí vzorků. Průměr a střední kinetická teplota (MKT) mají stejnou váhu pro každý vzorek. Při změnách intervalu to ovlivní výsledek. RANGE.CSV je výstup pro tabulkový procesor. Pro opětovné načtení použijte DATA.CSV. Místní profily a poznámky závisí na přístupu prohlížeče k místnímu úložišti.
- Displej 9901 až 9903 hlásí neúspěšnou přípravu nebo převod ADC, 9904 údaj mimo tabulku čidla, 9905 chybu paměti nebo zápisu a 9906 nedostupný čas. Symbol baterie se objeví pod 2,5 V a zhasne od 2,6 V. Pod 2,2 V se zápis měření pozastaví do návratu na 2,4 V. Napětí se při úspěšném čtení obnovuje po 30 měřeních čidla. Pro odhad výdrže zadejte kapacitu v mAh a změřený průměrný odběr v µA.

## English

Maintenance release for ThermoStick. Back up the CSV and text files first. For an existing ThermoStick updater, copy only FIRMWARE.BIN to TSUPDATE and safely eject. Keep power connected. Verify the version and clock in STATUS.TXT on return. See [update entry and base features](FLASH-20.md).

1. Open START.HTM and choose Quick setup. Review the name, mode and alarms. Advanced reveals additional applicable fields. Copy CONFIG.TXT to the drive or use Apply settings via HID.
2. In Chrome or Edge, choose Live → Connect. Automatic connection requires one matching device with permission. Use Set time after clock loss. The simulated LCD shows live Celsius readings. The supply voltage does not determine cell charge. The memory meter counts occupied pages.
3. The graph and files are snapshots. Eject, tap and reopen START.HTM to refresh. Exit full screen with Esc. Run names and descriptions stay in browser storage, keyed by snapshot name and run start. CSV excludes notes. File path changes or timestamp corrections may affect lookup.
4. Live → Restore previous configuration requires two distinct valid profiles. Check auto-start and mode afterwards. The schedule, compression, history and firmware remain intact. Remount and reopen the page. Code 7 indicates a stale generation or unavailable previous profile.
5. SENSOR ERROR indicates invalid sensor data. On STORAGE ERROR save readable files and check storage before further use. Recovery can be partial.

### Yellow button

Tap the yellow button with less than 0.42 s between taps. The selection lasts about 7 s. Statistics require recorded samples.

- **1×** Current temperature
- **2×** Minimum since recording started
- **3×** Maximum since recording started
- **4×** Average since recording started
- **5×** Supply voltage in mV. USB may supply power while connected.

A tap also acknowledges a cleared alarm. After safe eject, the first tap refreshes the USB files. Reopen START.HTM.

Hold for 2 s to pause or resume logging when available. Thermometer mode has no pause.

Caution! After ejecting with a valid CLEAR.TXT or UPDATE.TXT, holding for 2 s within 30 s confirms history erasure or update mode. Tap to cancel. Holding the button during power-up starts the TSUPDATE updater.

### Deleting USB files

The USB drive shows a snapshot. Deleting files leaves readings and settings intact. Safely eject and tap to regenerate files. If a write fails, stop editing and remount the drive. Do not format the drive. CLEAR.TXT followed by button confirmation permanently erases history.

### Version 2.2.1 limitations

- Adjusting a working clock preserves run or pause state. Sending an identical profile via HID also preserves it. First clock recovery and changed profiles may apply AUTO_START. Schedules, sensor failures, storage protection and low voltage take precedence.
- Use START.HTM from the connected device. The page refuses an HID identity mismatch. Connect the standalone demo manually. When changing devices, close the old page and open the new one.
- RUN indicates active history recording, STOP a recording block and PAUSE a manual pause. Active thermometer and monitor modes report LIVE in STATUS.TXT and leave the LCD RUN icon off. Disk status reflects mount time.
- Schedules and recorded times use UTC. UTC_OFFSET is stored in the profile. Local chart time uses the computer time zone. CSV prefixes R and E indicate relative and estimated timestamps. The device retains offsets for the last 22 relative sessions.
- NORMAL keeps the LCD on with an active PC. ECO respects display settings. PERFORMANCE skips deep sleep. DISPLAY_INTERVAL controls rotation between current, minimum and maximum readings. With USB_LOGGING=NO, ejecting can resume sampling while the cable remains connected. Allow a full sampling interval when checking the counter.
- STOP halts logging when full. CIRCULAR replaces the oldest page of up to 26 regular or 126 compressed samples. Recording may wait for eject to protect the mounted snapshot.
- The threshold gap must exceed twice the hysteresis. Choose separate field and decimal separators. Export normalizes inactive fields to default or mode-specific values. CONFIG.TXT supports up to 8 KiB. HID uses a compact profile up to 512 bytes.
- Comparison aligns by sample index. Mean and mean kinetic temperature (MKT) give equal weight to each sample. Varying the interval affects interpretation. RANGE.CSV targets spreadsheets. Use DATA.CSV to reopen readings. Local profiles and annotations depend on browser storage.
- LCD codes 9901 through 9903 indicate ADC setup or conversion failure, 9904 an out-of-table reading, 9905 storage or write failure and 9906 unavailable time. The battery warning appears below 2.5 V and clears at 2.6 V. Logging pauses below 2.2 V until 2.4 V. After a successful reading, supply voltage is sampled again after 30 sensor measurements. The runtime estimate requires capacity in mAh and measured average current in µA.

## Konfigurace / Configuration

Všechny klíče jsou povinné, každý právě jednou. Tabulka uvádí výchozí hodnoty editoru. Při prvním spuštění bez uloženého profilu používá firmware jiné hodnoty u šesti položek. Jde o INTERVAL=1, DISPLAY_INTERVAL=1, AUTO_START=YES, ALARM=NO, EVENT_LOG=NO a RESUME=NO. Výchozí hodnoty v editoru upraví jen návrh. Po použití profilu zkontrolujte stav měření.

Include each key exactly once. The table shows editor defaults. A blank device uses six overrides on first boot, listed above. Reset draft only affects the editor. Check recording after applying settings.

| Klíč / Key | Výchozí / Default | Česky | English | Rozsah / Range |
|---|---|---|---|---|
| `NAME` | ThermoStick_01 | Název zařízení | Device name | 1–24 znaků A–Z a–z 0–9 _ - |
| `UNIT` | C | Jednotka displeje | Display unit | C (°C), F (°F) |
| `UTC_OFFSET` | +01:00 | Posun vůči UTC | UTC offset | ±HH:MM (−12:00 … +14:00) |
| `MODE` | LOGGER | Provozní režim | Operating mode | LOGGER (Záznamník), THERMOMETER (Teploměr), MONITOR (Hlídání mezí), BLACKBOX (Černá skříňka) |
| `INTERVAL` | 60 | Interval měření (s) | Sample interval (s) | 1 … 86400, celé číslo |
| `OFFSET` | 0 | Korekce (°C) | Correction (°C) | -10 … 10, krok 0.1 |
| `AUTO_START` | NO | Automatický start | Automatic start | YES (Ano), NO (Ne) |
| `RESUME` | YES | Pokračovat po výpadku | Resume after power loss | YES (Ano), NO (Ne) |
| `MEMORY_MODE` | CIRCULAR | Při zaplnění paměti | When memory fills | CIRCULAR (Přepsat nejstarší), STOP (Zastavit) |
| `EVENT_LOG` | YES | Záznam událostí | Record events | YES (Ano), NO (Ne) |
| `ALARM` | YES | Zapnout alarmy | Enable alarms | YES (Ano), NO (Ne) |
| `ALARM_LOW` | 2 | Dolní mez (°C) | Low limit (°C) | -50 … 100, krok 0.1 |
| `ALARM_HIGH` | 8 | Horní mez (°C) | High limit (°C) | -50 … 100, krok 0.1 |
| `ALARM_DELAY` | 300 | Zpoždění (s) | Delay (s) | 0 … 86400, celé číslo |
| `HYSTERESIS` | 0.5 | Hystereze (°C) | Hysteresis (°C) | 0 … 20, krok 0.1 |
| `ALARM_LATCH` | YES | Ponechat indikaci alarmu | Latch alarm indication | YES (Ano), NO (Ne) |
| `DISPLAY` | ALWAYS | Displej | Display | ALWAYS (Trvale), BUTTON (Po stisku), OFF (Vypnuto) |
| `DISPLAY_TIMEOUT` | 15 | Doba po stisku (s) | Button timeout (s) | 1 … 3600, celé číslo |
| `DISPLAY_INTERVAL` | 5 | Obnova displeje (s) | Refresh interval (s) | 1 … 3600, celé číslo |
| `DISPLAY_ROTATE` | NO | Střídat údaje | Rotate readings | YES (Ano), NO (Ne) |
| `POWER_MODE` | NORMAL | Spotřeba | Power mode | NORMAL (Automatická · USB / ECO), ECO (Úsporná), PERFORMANCE (Vysoký výkon) |
| `USB_LOGGING` | YES | Měřit při připojení | Log while connected | YES (Ano), NO (Ne) |
| `CSV_SEPARATOR` | SEMICOLON | Oddělovač polí CSV | CSV field separator | SEMICOLON (Středník), COMMA (Čárka), TAB (Tabulátor) |
| `DECIMAL_SEPARATOR` | COMMA | Desetinný oddělovač CSV | CSV decimal separator | DOT (Tečka), COMMA (Čárka) |
