# ThermoStick 2.5.0-rc5 · [testy spotřeby a USB](docs/POWER-250.md)

Opakovaně použitelný USB teploměr se záznamem teploty pro desku s STM32L073CZT6. Česká i anglická aplikace, návod a konfigurace jsou uložené přímo v zařízení. K běžnému používání stačí prohlížeč.

Na Přehledu vyberte **Eco** (kontrola USB každých 30 s), **Normal** (každých 6 s) nebo **Performance** (USB stále aktivní). Kliknutím uložíte jen režim spotřeby. Krátkým stiskem tlačítka USB probudíte ihned.

[English](README.md) · [Podrobný návod](docs/INSTALL.md#česky) · [Význam symbolů LCD](FLASH-223.md#co-znamená-údaj-na-lcd) · [Konfigurace](docs/INSTALL.md#česky)

![Česká ukázka přehledu se simulovanými hodnotami](docs/images/overview-cs.png)

## První použití

Po čisté instalaci běží **Teploměr**. Jednotka teploty bliká jednou za dvě sekundy, číslice zůstávají viditelné. Pro ukládání měření zvolte **Záznamník**. Aktualizace zachová uložený profil. Po vymazání historie spusťte záznam ručně i při zapnutém automatickém startu.

1. Připojte teploměr a otevřete **START.HTM**. Graf ukazuje snímek pořízený při připojení. Najetím na bod zobrazíte teplotu. Graf lze přibližovat a posouvat.
2. V **Nastavení** klikněte na **Připojit ThermoStick**, zvolte režim a klikněte na **Uložit do zařízení**. Historii smažete po potvrzení přímo v Údržbě.
3. Pro nový snímek bezpečně vysuňte disk, krátce klepněte na tlačítko a otevřete nový START.HTM. Měření můžete uložit jako **DATA.CSV** a události jako **EVENTS.CSV**.
4. Pro živé údaje použijte v Edge nebo Chromu **Živě → Připojit**. Přístup HID povolte pouze důvěryhodné stránce. Po připojení se mohou automaticky seřídit hodiny.

## Čas, tlačítko a diagnostika

V DATA.CSV i EVENTS.CSV je na konci datum a čas UTC. První sloupec zůstává zachovaný. E značí odhad, u R bez známého data je poslední sloupec prázdný.

V záložce Živě zaškrtněte **Windows RTC + LCD · CET/CEST** a uložte plán. Nová zařízení mají volbu zapnutou, dříve uložené plány zachovají pevný posun. Volba platí pro čas na LCD i obnovu času ze systémové složky Windows. Po vypnutí se použije UTC_OFFSET. Při změně času mezi 02:00 a 02:59 se zařízení na místní čas nespoléhá. Připojte ThermoStick na kartě Živě a synchronizujte UTC s počítačem.

Sedm klepnutí ukáže místní čas ve formátu HHMM nebo rtc při neznámém čase. Osm ukáže procento obsazených stránek záznamu na jedno desetinné místo. V záložce Živě stáhnete diagnostiku DEVICE.JSON nebo po potvrzení zařízení restartujete. Profil i historie zůstanou uložené.

## Instalace

Číslo `240` v názvech souborů označuje rozložení paměti řady 2.4. Obsahují aplikaci **2.5.0-rc5**. Balíčky stáhněte do počítače a vyberte v START.HTM. Na disk teploměru je nekopírujte.

- **Aktualizace přes USB** používá [FIRMWARE.BIN](artifacts/FIRMWARE.BIN). Soubor vyberte v START.HTM na kartě Nastavení, klikněte na Aktualizovat a po objevení TSUPDATE povolte přenos.
- **Aktualizace zavaděče B** používá [LOADER.BIN](artifacts/LOADER.BIN). Obnovu provádí samostatný stupeň A. Při chybě aplikace podržte tlačítko 10 s pro vstup do B. Pusťte a podržte dalších 10 s pro vstup do A. Krátké klepnutí spustí platný následující stupeň. Při držení na 2 s se měření přepne až po uvolnění.
- **Přechod ze starého zavaděče** vyžaduje jednorázově [ts240-migrate.hex](artifacts/ts240-migrate.hex) přes SWD. **Vymaže měření, události a stav záznamu.** Exportujte oba CSV soubory. Mažte pouze adresované stránky, aby zůstal profil a servisní údaje.
- **První instalace přes SWD** používá [ts240-install.hex](artifacts/ts240-install.hex). Přepíše původní firmware a vymaže oblasti pro data ThermoSticku. Předem ověřte typ desky a uložte potřebná data.
- **Ukázka bez zařízení** je v [USB/START.HTM](USB/START.HTM). Stáhněte soubor a otevřete ho místně.

[Postup instalace a obnovení](docs/INSTALL.md) · [Kontrolní součty](artifacts/SHA256SUMS) · [Sestavení a testy](docs/BUILD.md)

Přesnost a výdrž baterie závisí na konkrétní desce. Experimentální firmware nemá kalibrační certifikát.
