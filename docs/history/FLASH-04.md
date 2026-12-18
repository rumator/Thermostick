> Historical notes. Use the [current guide](../../FLASH-222.md) for installation. Old images and bench captures are omitted.

# ThermoStick 0.4

## Česky

Po připojení otevři START.HTM a načti DATA.CSV. Soubory na disku zachycují stav při připojení, zatímco měření může dál pokračovat.

- Pro nový snímek vysuň THERMOSTICK ve Windows, počkej na zmizení disku a krátce klepni na žluté tlačítko. Můžeš také odpojit a znovu připojit USB.
- Podrž tlačítko alespoň dvě sekundy pro pozastavení nebo pokračování záznamu. Tlačítko před dalším podržením pusť.
- Před úpravou načti do editoru CONFIG.TXT přímo z desky. Nahraď jej novou verzí se stejným názvem, vysuň disk a po novém připojení ověř konfiguraci i její číslo v STATUS.TXT.
- Disk podporuje pouze omezený zápis CONFIG.TXT a TIME.TXT. Po vysunutí se změny zpracují. Úprava času je zatím dočasná. Editor 0.2 obsahuje i dosud nezapojené volby.
- Záznam a konfigurace přežijí reset. Po resetu rozhoduje AUTO_START, stav ruční pauzy se neukládá. Po ztrátě napájení není zajištěna inicializace hodin. Pokud jsou hodiny za posledním záznamem, měření se pozastaví. Kód 9905 označuje chybu úložiště.
- Kapacita činí nejvýše 5 694 pravidelných měření, při intervalu 2 s přibližně 3 h 10 min. Pauza nebo změna intervalu může zkrátit využitelnou kapacitu. V kruhovém režimu se uvolňují nejstarší stránky po 26 vzorcích. Pokud by zápis přepsal data připojeného snímku, záznam se dočasně zastaví. Pro delší měření vysuň disk a odpoj USB.
- Po pěti sekundách neaktivity USB procesor mezi kontrolami usíná. Jde o lehký spánek s milisekundovým probouzením. Výdrž baterie ani přesnost teploty nebyly změřeny.

## English

Open START.HTM and import DATA.CSV. The mounted files are a snapshot. Eject in Windows, wait for the volume to disappear, then tap the button to refresh. Hold for two seconds to pause or resume logging. Load the board CONFIG.TXT before editing, replace it, eject and check the new generation in STATUS.TXT. Only configuration and clock files are supported. Clock adjustment is volatile.

Settings and samples survive reset. AUTO_START determines startup behavior. Pause state is volatile. Cold RTC setup, deep sleep, alarms, specialized modes, event history and complete editor option coverage remain unfinished. The firmware requires a running RTC. A backward clock pauses recording. Fault 9905 indicates storage trouble. The maximum is 5,694 regularly spaced samples. Gaps may reduce capacity. Circular overwrite releases a page at a time. Logging waits if overwriting would invalidate a mounted snapshot. Eject and disconnect for longer recordings. Shallow sleep starts after five seconds of USB inactivity. Battery life and measurement accuracy are unverified.

## Board-specific memory map

| Address range | Purpose |
| --- | --- |
| 0x08000000–0x0800C07F | Installed application, 49,280 bytes |
| 0x0800C080–0x0800FBFF | Reserved for application growth |
| 0x0800FC00–0x0800FDFF | Two 256-byte configuration slots, CRC32 and generation |
| 0x0800FE00–0x08016BFF | 220 log pages of 128 bytes, one spare |
| 0x08016C00–0x0802FFFF | Preserved original data |
| 0x08080000–0x080817FF | Preserved data EEPROM |

These addresses were verified on this board. Never assume a different board has blank storage. Copy all memory before installation. Do not erase the entire chip during updates. The previous application alone does not restore previous data. Keep the private board backups separate.

## Verification

Run python tests/run.py with Arm GNU GCC, Python, Unicorn and Node. The 0.4 target is built by board/flash_build.py. Only artifacts/thermostick-04.bin is the current firmware. Earlier versions and diagnostic probes are historical.

The first candidate rejected nonblank pages and stopped before writing. The corrected layout was verified blank. Hardware checks covered three configuration commits, reset recovery, a physical button refresh, shallow sleep and a USB reconnect. The 157-row capture preserved all 143 pre-disconnect rows and added 14 samples at two-second spacing. Earlier programming resets caused gaps elsewhere in the recording. The long hold and a full 5,694-sample snapshot were tested in emulation. No battery removal or physical power-cut endurance test was performed.
