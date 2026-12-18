> Historical notes. Use the [current guide](../../FLASH-222.md) for installation. Old images and bench captures are omitted.

# ThermoStick 0.5

## Česky

Otevři START.HTM na disku THERMOSTICK. V editoru vždy nejprve načti CONFIG.TXT z desky. Ulož upravenou konfiguraci pod stejným názvem, bezpečně vysuň disk a počkej, až zmizí. Krátké stisknutí tlačítka potom připojí nový snímek souborů. Podržení na dvě sekundy pozastaví nebo obnoví záznam. DATA.CSV se během připojení nemění.

### Alarm

Meze nastav ve °C. Teplota musí být mimo povolené pásmo po dobu ALARM_DELAY. Po návratu se výstraha zruší až za hranicí hystereze. Například při horní mezi 8 °C a hysterezi 0,5 °C je nutný návrat na 7,5 °C nebo níže. Volba ALARM_LATCH ponechá výstrahu po návratu až do krátkého stisknutí. Aktivní alarm nelze potvrzením vypnout. Počet alarmů platí od startu firmwaru. Stav a počet se neukládají do historie. Stav v STATUS.TXT odpovídá okamžiku připojení.

### Hodiny

Po úplné ztrátě napájení firmware spustí oscilátor LSE. Pokud chybí čas, zastaví záznam a při funkčním LCD zobrazí 9906. Vygeneruj v editoru TIME.TXT podle času PC, zkopíruj ho do kořenové složky disku a vysuň disk. Po připojení zkontroluj STATUS.TXT i čas posledního vzorku. Čas musí být novější než poslední záznam. Hodiny se nastavují v UTC a vyžadují napájení. Při nefunkčním oscilátoru soubor sám problém nevyřeší.

### Kapacita a omezení

Maximálně 5 694 pravidelných vzorků. Pauzy a změny intervalu mohou kapacitu snížit. V kruhovém režimu se uvolňuje vždy nejstarší stránka. Pokud by zápis poškodil připojený snímek, záznam čeká na vysunutí. Při delším měření odpoj USB. Podporovaný zápis na disk je omezený na CONFIG.TXT a TIME.TXT. Po restartu rozhoduje AUTO_START. Ruční pauza se neukládá. Specializované režimy, trvalý deník událostí a část voleb editoru nejsou dokončené. Čidlo není kalibrované.

## English

Open START.HTM, load the board CONFIG.TXT, edit and replace the file. Eject in Windows, wait for the volume to disappear and tap the button to publish another snapshot. A two-second hold pauses or resumes logging. DATA.CSV remains frozen while mounted. Only configuration and clock files are supported for import.

Set temperature limits in Celsius. ALARM_DELAY requires a sustained excursion. Hysteresis controls recovery. ALARM_LATCH retains a recovered warning until a short tap. Active warnings cannot be dismissed. STATUS.TXT is a snapshot. Alarm count and latch are volatile.

After RTC power loss the board starts LSE and waits for UTC. Code 9906 means the clock is unavailable. Generate TIME.TXT in the editor, copy to the drive root, eject and check STATUS.TXT and the latest sample after reconnecting. Use a time newer than the last sample. The hardware calendar needs power.

Capacity is at most 5,694 regularly spaced samples. Gaps reduce capacity. Logging waits if overwriting would invalidate a mounted snapshot. Disconnect USB for extended recordings. AUTO_START determines startup behavior. Pause state is volatile. Specialized modes, lasting event history and some editor settings are incomplete. Temperature accuracy and battery life are unverified.

## Build

Run python tests/run.py with Arm GNU GCC, Python, Unicorn and Node. The current program is artifacts/thermostick-05.bin at 0x08000000. Preserve configuration slots at 0x0800FC00 and 0x0800FD00 and the log at 0x0800FE00 through 0x08016BFF. Do not mass erase. Historical files and SRAM probes are separate from the current firmware.

## ECO a ověření / ECO and verification

V režimu ECO procesor po pěti sekundách neaktivity USB zkouší STOP a probouzení časovačem RTC, tlačítkem a USB. Při zkoušce bylo zaznamenáno sedm návratů ze STOP. Celý testovací úsek obsahuje 39 nových vzorků bez mezery. Režim NORMAL nadále používá lehký spánek. Spotřeba a výdrž baterie nebyly změřeny.

Pokud je čas PC pozadu, pozastav měření podržením tlačítka. Počkej, až čas PC překročí čas posledního vzorku. Teprve potom vytvoř nový TIME.TXT a vysuň disk co nejdřív po zkopírování. Starší čas se odmítne a stav běžícího záznamu se nezmění. Po platné změně času se použije AUTO_START.

In ECO, five seconds without USB traffic enables STOP with RTC, button and USB wake sources. The bench counter recorded seven returns. The test included debugger USB switching as well as a physical reconnect. The 39 new samples were spaced two seconds apart. No battery current or lifetime measurement was performed. NORMAL continues to use shallow sleep.

When PC time trails the last reading, pause first. Generate TIME.TXT only after PC time passes the last sample, then eject promptly. A rejected timestamp does not stop logging. A successful time change uses AUTO_START. On this board the time survived MCU reset. Total power loss was tested in the emulator only.

The alarm test used an 8 °C upper limit and 7 s delay at about 24 °C. Both warning segments were set in LCD RAM. The original configuration was restored. The final USB capture matched 539 samples read directly from FLASH. Programming and time synchronization created short gaps outside the ECO test. Pre-existing EEPROM bytes and FLASH outside the application and storage regions matched the backup.

Bench evidence includes alarm status, ECO snapshot, rejected time and post-reset CSV. The firmware was developed with reference to ST's [RTC driver](https://github.com/STMicroelectronics/stm32l0xx-hal-driver/blob/master/Src/stm32l0xx_hal_rtc.c) and [RTC wake-up definitions](https://github.com/STMicroelectronics/stm32l0xx-hal-driver/blob/master/Inc/stm32l0xx_hal_rtc_ex.h).
