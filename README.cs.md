# ThermoStick 2.2.3

Opakovaně použitelný USB teploměr se záznamem teploty pro desku s STM32L073CZT6. Česká i anglická aplikace, návod a konfigurace jsou uložené přímo v zařízení. K běžnému používání stačí prohlížeč.

[English](README.md) · [Podrobný návod](FLASH-223.md) · [Význam symbolů LCD](FLASH-223.md#co-znamená-údaj-na-lcd) · [Konfigurace](FLASH-223.md#konfigurace--configuration)

![Česká ukázka přehledu se simulovanými hodnotami](docs/images/overview-cs.png)

## První použití

1. Připojte teploměr a otevřete **START.HTM**. Graf ukazuje snímek pořízený při připojení. Najetím na bod zobrazíte teplotu. Graf lze přibližovat a posouvat.
2. V **Nastavení** vyberte režim, interval a případné alarmy. Nahraďte soubor **CONFIG.TXT** na disku a disk bezpečně vysuňte.
3. Krátce stiskněte tlačítko a znovu otevřete START.HTM. Měření můžete uložit jako **DATA.CSV** a události jako **EVENTS.CSV**.
4. Pro živé údaje použijte v Edge nebo Chromu **Živě → Připojit**. Přístup HID povolte pouze důvěryhodné stránce. Po připojení se mohou automaticky seřídit hodiny.

Po ztrátě hodin může zařízení převzít čas z adresáře vytvořeného Windows. Nastavte správný **UTC_OFFSET**, v Česku +01:00 v zimě a +02:00 v létě. Hláška `rtc` může na LCD vypadat jako `rtr`. [Podrobnosti](FLASH-223.md#automatické-nastavení-hodin-ve-windows)

## Instalace

- **Aktualizace stávajícího ThermoSticku** používá [FIRMWARE.BIN](artifacts/FIRMWARE.BIN) na disku **TSUPDATE**. Zachová zavaděč, profil a historii.
- **První instalace přes SWD** používá [ts223-install.hex](artifacts/ts223-install.hex). Přepíše původní firmware a vymaže oblasti pro data ThermoSticku. Předem ověřte typ desky a uložte potřebná data.
- **Ukázka bez zařízení** je v [USB/START.HTM](USB/START.HTM). Stáhněte soubor a otevřete ho místně.

[Postup instalace a obnovení](docs/INSTALL.md) · [Kontrolní součty](artifacts/SHA256SUMS) · [Sestavení a testy](docs/BUILD.md)

Přesnost a výdrž baterie závisí na konkrétní desce. Experimentální firmware nemá kalibrační certifikát.
