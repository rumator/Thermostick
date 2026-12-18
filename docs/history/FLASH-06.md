> Historical notes. Use the [current guide](../../FLASH-222.md) for installation. Old images and bench captures are omitted.

# ThermoStick 0.6

## Česky

Otevři START.HTM na disku THERMOSTICK. V Přehledu vyber DATA.CSV pro graf nebo EVENTS.CSV pro historii alarmů. V Nastavení nejprve načti CONFIG.TXT z desky. Nahraď jej upraveným souborem, disk bezpečně vysuň a po jeho zmizení krátce klepni na tlačítko. STATUS.TXT obsahuje režim, stav a statistiky při připojení. Soubory jsou snímek, pro nové údaje disk znovu vysuň a připoj.

| Režim | Chování |
| --- | --- |
| LOGGER | Pravidelný záznam. Při zaplnění se zastaví nebo uvolní nejstarší stránku. Alarmy jsou volitelné. |
| THERMOMETER | Zobrazuje teplotu v nastaveném intervalu. Nezapisuje měření ani události a zachová starší historii. |
| MONITOR | Kontroluje meze bez pravidelného zápisu teplot. Zapni EVENT_LOG pro uchování alarmů a návratů do pásma. |
| BLACKBOX | Kruhový záznam. Po prvním alarmovém vzorku uloží ještě 12 vzorků a přejde do FROZEN. Restart záznam znovu nespustí. Pro nové spuštění podrž tlačítko dvě sekundy. |

Dlouhý stisk přepíná pauzu u všech režimů kromě teploměru. Při AUTO_START=NO se po změně profilu čeká na stisk. RESUME obnoví uloženou ruční pauzu nebo běh stejného profilu po restartu. Krátký stisk také potvrdí odeznělý alarm. V režimu USB_LOGGING=NO se měření při aktivně připojeném disku pozastaví. CLOCK a ECO jsou popsány v [návodu 0.5](FLASH-05.md).

- DATA.CSV MIN/MAX je rozsah uložených dat. Session MIN/MAX platí od posledního startu nebo změny profilu. Při střídání displeje se cyklicky ukazuje hodnota, minimum a maximum relace. Graf počítá statistiky pouze pro viditelný výřez.
- Při EVENT_LOG=YES zůstávají v EVENTS.CSV události LOW, HIGH a RECOVERY s časem UTC a teplotou v °C. Kapacita je až 96 událostí. Po zaplnění se uvolní osm nejstarších pozic najednou. Počítadlo alarmů od startu je samostatné. Historie se vypnutím alarmů nemaže.
- Při intervalu 2 s se vejde přibližně 14 h 15 min dat. Maximálně 25 662 pravidelných měření. Pauzy a změny intervalu kapacitu zkracují. Při dosažení hranice připojeného snímku se čeká na vysunutí. Pro dlouhé měření odpoj USB. Před opětovným spuštěním černé skříňky si potřebné záznamy zkopíruj do PC.
- Na zkoušené desce jsou dva testovací alarmy HIGH při 24,2 °C. Byla nastavena horní mez 8 °C. Testy a nahrávání způsobily mezery v historii. Závěrečný profil je LOGGER, 2 s, alarmy vypnuté. Přesnost a výdrž baterie nejsou ověřené.

## English

Open START.HTM on THERMOSTICK. Load DATA.CSV for the graph or EVENTS.CSV for alarm history. Load the board CONFIG.TXT before editing. Replace it, eject safely, wait for the volume to disappear and tap to refresh. STATUS.TXT records the mounted snapshot. Files stay frozen until the next mount.

| Mode | Behavior |
| --- | --- |
| LOGGER | Periodic samples, optional alarms, stop or overwrite at capacity. |
| THERMOMETER | Live readings with no new history or alarms. Existing files are retained. |
| MONITOR | Threshold monitoring without periodic storage. Enable EVENT_LOG for alarm and recovery records. |
| BLACKBOX | Circular storage through the trigger and 12 subsequent samples. FROZEN survives reset. Hold two seconds to rearm. |

Hold for two seconds to pause or resume recording. The thermometer has no pause. A tap acknowledges a recovered alarm. AUTO_START=NO waits for a hold after configuration. RESUME restores saved run state for the same configuration. USB_LOGGING=NO suspends sampling while mounted. See [0.5 instructions](FLASH-05.md) for RTC and ECO.

DATA.CSV extrema cover retained history. Session extrema start over on reset or configuration change. Display rotation cycles through reading, session minimum and session maximum. Chart statistics cover the visible range. The event file holds up to 96 LOW, HIGH and RECOVERY entries in UTC and °C. Rollover frees eight slots at once. The count since boot is separate. Disable alarms without deleting past events.

The theoretical maximum is 25,662 periodic samples. Gaps and interval changes consume additional pages. Recording waits if overwrite would invalidate the mounted snapshot. Disconnect USB for extended recordings. Save black box files before rearming. Battery life and accuracy remain unverified.

## Installation and verification

This build is installed on the test board. The prior 0.5 application alone cannot recover the former second bank. Keep the private pre-upgrade backup separate. A different board needs a verified backup and compatible storage layout, including an empty second bank or valid 0.6 log pages. Do not mass erase. Do not install older images over an expanded log.

| FLASH offset | Contents |
| --- | --- |
| 00000–0DD7F | 56,704-byte program including bilingual editor |
| 0FC00–0FDFF | Two configuration slots |
| 0FE00–16BFF | Original 220 log pages |
| 16C00–175FF | Preserved gap |
| 17600–17BFF | 96 CRC-protected alarm entries |
| 17C00–17FFF | Run state and black box trigger journal |
| 18000–2FFFF | 768 additional log pages |

One spare page supports rollover. Each page holds 26 samples. The separate 6 KiB EEPROM is unchanged. The activation and post-trigger checkpoint use separate flash writes. Sudden battery loss during a write was not physically tested.

Run python tests/run.py with Python, Node, Arm GNU GCC and Unicorn. Run python tests/browser.py with the Chromium executable path and Python Playwright for the offline UI. The emulator checked full capacity, a bank crossing, a torn event record, a wrapped journal, and a reset during post-trigger capture. The actual board ran all four modes. The thermometer retained the same 783 samples as monitor. The black box retained 796 after reset. The final logger export includes both test excursions in its time range. The monitor recorded only an event.
