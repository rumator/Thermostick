> Historical notes. Use the [current guide](../../FLASH-222.md) for installation. Old images and bench captures are omitted.

# ThermoStick 1.1

## Provoz pouze z USB

Na zkoušené desce se po odpojení baterie i ST‑LINKu podařil studený start pouze z USB počítače. Teploměr ukázal 24,3 °C a orientační napájení 2,92 V. Při vyjmutí baterie se zapojeným USB a ST‑LINKem pokračovalo měření po dvou sekundách. Bez baterie znamená vytažení USB úplný výpadek. Pro obnovení snímku disk bezpečně vysuň a klepni na tlačítko bez odpojení kabelu.

## Po výměně baterie

Otevři START.HTM na připojeném disku. V STATUS.TXT znamená UTC OK platný kalendář. REL znamená měření podle času od zapnutí. Při AUTO_START=YES pokračuje záznam, pokud ho neblokuje ruční pauza obnovená ze zálohy, stav FROZEN, režim měření nebo plná paměť. Neplatný čas s nefunkčním oscilátorem stále zastaví záznam.

1. Při REL otevři Nastavení a vytvoř nový TIME.TXT podle správně nastavených hodin počítače.
2. Zkopíruj ho ihned do kořene disku a bezpečně vysuň. Zachovej napájení.
3. Po zmizení jednotky krátce klepni na tlačítko. Zkontroluj UTC OK v novém snímku. Při odmítnutí použij čerstvý soubor a ověř čas počítače i poslední známý vzorek.

R označuje relaci a sekundy od inicializace hodin. Znak ≈ označuje dopočet podle poslední synchronizace dané relace. Odchylku způsobuje hlavně prodleva od vytvoření souboru do vysunutí. Starší relace bez synchronizace zůstávají relativní. Přístroj si uchovává převody posledních 22 výpadků hodin. Po překročení tohoto počtu se starší odhady opět zobrazí jako relativní. Ulož si po synchronizaci kopii START.HTM a CSV. Při výpočtu doby mimo meze se vynechávají přechody mezi různými typy času.

## Napájení

Původní volba NORMAL nyní znamená automatický provoz. Aktivní datové spojení s PC drží displej zapnutý. Po pěti sekundách bez USB komunikace se aktivuje ECO a použije se nastavení displeje. Výslovné ECO ponechá nastavení displeje i na USB. PERFORMANCE nepoužívá hluboký spánek. USB_LOGGING=NO nadále pozastaví záznam při aktivním připojení. Napájecí zdroj bez dat se může chovat stejně jako odpojené USB. VDD není měřením zbývající kapacity baterie. Zdroj napájení vybírá zapojení desky.

## English

A cold start with only the PC USB port connected was verified on the test board with the battery and ST‑LINK removed. With no cell, unplugging USB removes power. To refresh, safely eject and tap without unplugging.

Open START.HTM on the USB drive. UTC OK indicates a running calendar. REL indicates seconds since the clock was initialized. Recording follows auto-start, pause, mode and memory settings. A failed oscillator still blocks logging. Generate a fresh TIME.TXT from the computer clock, copy it immediately to the root and safely eject. Keep power connected. Tap after the volume disappears and check the new status. Stale or overlapping time anchors can be rejected.

R identifies a relative session. The ≈ symbol marks reconstructed UTC, with uncertainty including file transfer delay. Only the current session can be anchored after clock loss. Older unanchored sessions stay relative. Offsets for the latest 22 clock-loss sessions are retained. Earlier estimates revert to relative time, so archive a snapshot and CSV after synchronization.

NORMAL now selects automatic operation. A communicating USB host keeps the display on. Five seconds without USB traffic activates Eco and restores the display policy. Explicit ECO keeps that policy on USB. PERFORMANCE disables deep sleep. USB_LOGGING remains effective. Charging ports without data can look disconnected. Hardware determines the power source.

## Storage and compatibility

The layout in [1.0](FLASH-10.md) still applies. Use FIRMWARE.BIN for USB or thermostick-11.bin for initial installation. Avoid downgrading with relative sessions. Older readers cannot decode the extended log page headers. The service pages store two CRC-protected generations of the name, erase marker, epoch counter and clock offsets. The epoch counter has a hard limit of 4095. At that limit fresh UTC is required after clock loss.

DATA.CSV and EVENTS.CSV keep fixed-width rows. In the first column ten decimal digits denote Unix UTC seconds. R followed by three hexadecimal session digits and six base-36 digits denotes elapsed seconds. E followed by nine hexadecimal digits denotes estimated Unix UTC seconds. START.HTM decodes all forms. Existing decimal-only parsers require changes for tagged rows.

Build with python build.py and python board/flash_build.py. Run python tests/run.py with Unicorn, plus tests/browser.py and board/test_snapshot.py with Playwright as described in the 1.0 guide. artifacts/relative.htm is a synthetic two-outage example.
