> Historical notes. Use the [current guide](../../FLASH-222.md) for installation. Old images and bench captures are omitted.

# ThermoStick 0.2 · engineering snapshot

## CZ — co lze vyzkoušet

V USB/START.HTM zvolte Načíst DATA.CSV a vyberte artifacts/simulation/DATA.CSV. Obsahuje 96 umělých hodnot, které prošly jádrem pro Cortex-M0+, zápisem do emulované paměti, čtením sektorů a nezávislým rozbalením FAT16. Graf uvádí časy v UTC. Body jsou rozložené podle pořadí vzorků. Vestavěná ukázka má nadále 25 hodnot.

Soubor artifacts/ThermoStick-demo.img je testovací obraz disku, nikoli software určený k zápisu do MCU. Soubory probe-sram jsou pouze diagnostika pro ladicí rozhraní. Nezapisujte je do FLASH ani EEPROM. Plný firmware pro nasazení zatím není k dispozici. Verze 0.2 neobsahuje odladěné ovladače fyzického USB, RTC, snímače, zápisu do paměti ani řízení spotřeby.

První kontrola desky vyžaduje zastavené měření, dostupný ST-LINK a souhlas s dočasným spuštěním diagnostiky v RAM. Diagnostika změní obsah RAM i nastavení periferií a přeruší běžící aplikaci. Kód neobsahuje operace zápisu do FLASH, EEPROM ani zálohované oblasti RTC. Po zkoušce je potřeba reset. Cílem je ověřit fyzický displej a přechody PH0 při stisku. Zobrazených 24,9 °C je testovací vzor.

## EN — verified scope

The local board photograph reads STM32L073CZT6. Device identifier 0x447 agrees with the family. The 192 KiB FLASH, 20 KiB SRAM and 6 KiB EEPROM budget is consistent with the [ST datasheet](https://www.st.com/resource/en/datasheet/stm32l073cz.pdf). See [RM0367](https://www.st.com/resource/en/reference_manual/rm0367-ultralowpower-stm32l0x3-advanced-armbased-32bit-mcus-stmicroelectronics.pdf) for peripheral registers.

The hardware probe is a standalone debugger experiment. It replaces RAM contents and interrupts the existing application. The physical board reached stage 2 in the SRAM probe. See BOARD-TEST.md. Neither the disk image nor the probe is an application firmware update.

### Board evidence

| Signal | Working assignment | Basis |
|---|---|---|
| LCD | PA1, PA2, PA8–10 and PB0, PB1, PB9–15 with AF1 | GPIO masks 0x0706 and 0xFE03 from board initialization |
| LCD RAM | Four low words from 0x40002414 with stride 8 | Segment mapping and emulation |
| Button | PH0, EXTI0 | GPIO input and EXTICR selection 5. Confirm physical polarity |
| Analog | PA5, candidate ADC channel 5 | Channel selection and analog mode. PA3 changes during acquisition. Confirm circuit before driving it |
| USB | PA11 and PA12 as device data lines | MCU pin functions. Physical USB connection and power sensing untested |

The SRAM linker limits the image to 0x20000000–0x20003FFF. The initial stack top is 0x20004F00. The debugger report at 0x20004F00 has seven little-endian words in this order — signature 0x54535031, stage, RCC_CSR, PH0 level, transition count, refresh count, last LCD_SR. Stage 2 means polling. E1 means the selected low-speed clock is unavailable, E2 means FCR synchronization timed out, E3/E4 mean an update timed out, E5 means the controller was not ready and EF indicates an exception. The probe expects a previously configured clock. It does not reset the clock domain. PH0 high selects 1234. PH0 low selects a fixed 24.9 °C and Run. The automatic test also switches these patterns on every second RTC second change. Physical mapping and debounce timing are provisional.

### Persistent data design

| EEPROM offsets | Slots | Contents |
|---|---:|---|
| 0000–01FF | 2 × 256 | Settings |
| 0200–027F | 2 × 64 | Separate signed correction in tenths of °C |
| 0280–087F | 16 × 96 | Run checkpoint, extrema, counters and alarms |
| 0880–17FF | 62 × 64 | Event history |

Each slot carries a seal, format and region, sequence number, payload size, payload, CRC-32/ISO-HDLC and inverted sequence. The seal is written last. Unexpected nonblank damaged records cause a failure when no valid copy exists. The EEPROM implementation is a memory interface, with test backends only. The firmware must never initialize an existing device image as an empty region without explicit provisioning.

A 128-byte simulated log page carries a 24-byte header and 26 four-byte records with signed tenths and complementary bits. One spare page protects rollover. A proposed 80 KiB log area would hold up to 16,614 contiguous readings before rollover. Partial pages reduce this count. Rollover drops a whole page. Timestamp gaps or interval changes start a new page. This design trades capacity for recovery. A per-sample checkpoint still needs endurance and power measurements before use at short intervals. The tests interrupt word writes at boundaries and inject corruption. They do not model interrupted physical erasure, battery brownouts or every ordering of event writes.

The black box uses twelve post-trigger readings. A run stops after that tail. Sensor faults stop acquisition. Integration must pass validated UTC and calibrated readings, keep the clock monotonic, and decide how to handle an unavailable RTC. A pending time request is only a return value until a real RTC driver consumes it.

### USB transport boundary

The read-only image builder exports START.HTM, CONFIG.TXT, STATUS.TXT and DATA.CSV. Its writable overlay stages 18 sectors, a 32-entry root and up to 128 FAT changes. It supports the two designated files and is not a general writable disk. Safe eject checks the chains and contents. Discard the overlay on unplug without eject. The model requires a stopped recorder. USB_LOGGING is tested in the sampling core only. Concurrent recording during a mounted snapshot requires a separate snapshot policy.

The single-LUN bulk-only state machine accepts 64-byte data packets. It covers the tested subset of SCSI. The separate RAM probe enumerated on Windows and exported a read-only FAT16 volume. Full endpoint recovery, production identifiers and host write patterns remain pending. A clock request and stored configuration are not an atomic hardware transaction. The HTML editor cannot silently access a local drive.

### Reproduce

From the project directory, with Python 3, Node, Unicorn 2.1.4 and Arm GNU GCC with newlib-nano available, run python tests/run.py. The independent browser suite requires Python Playwright and a Chromium executable. Run python tests/browser.py followed by the executable path. The Python harnesses execute ARM code with simulated peripherals and never access a connected programmer.
