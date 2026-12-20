function guidePage(){
 const g=$('guide'),title=t('Návod k použití','User guide'),search=t('Hledat v návodu','Search guide');
 const rows=(keys,cs,en)=>'<table>'+t(cs,en).split('|').map((v,i)=>'<tr><th scope="row">'+keys.split('|')[i]+'</th><td>'+v+'</td></tr>').join('')+'</table>';
 const topic=(cs,en,body)=>'<details><summary>'+t(cs,en)+'</summary>'+body+'</details>';
 g.innerHTML='<div class="row"><h1>'+title+'</h1><input type="search" id="findGuide" aria-label="'+search+'" placeholder="'+search+' · rtc, 9905…"></div><p role="status" hidden>'+t('Nic nenalezeno','No matches')+'</p>'+
 [
 ['První kroky','Getting started',
 topic('Připojení k PC','Connect to a PC',t('Otevřete START.HTM z disku v Chrome nebo Edge. Na kartě Živě klikněte na Připojit a vyberte ThermoStick. Graf uchová 300 bodů.','Open START.HTM from the drive in Chrome or Edge. In Live click Connect and select ThermoStick. The chart keeps 300 points.'))+
 topic('Jak začít měřit','Start recording',t('Výchozí Teploměr neukládá data. V Nastavení zvolte Záznamník, uložte profil a v Živě stiskněte Start.','Thermometer is the default and saves no readings. In Settings select Logger and save. In Live press Start.'))+
 topic('Obnovení souborů','Refresh files',t('Disk ukazuje stav při připojení. Bezpečně ho vysuňte, krátce stiskněte tlačítko a znovu otevřete START.HTM.','Drive files show a snapshot. Safely eject, tap once and reopen START.HTM.'))],
 ['Ovládání a displej','Controls and display',
 topic('Žluté tlačítko','Yellow button',t('Mezi stisky nechte méně než 0,42 s. Údaj se zobrazí na 7 s.','Tap less than 0.42 s apart. Selection lasts 7 s.')+
 rows('1×|2× Lo|3× Hi|4× AvG|5× bAt|6×|7×|8×|2 s|10 s','Teplota|Minimum|Maximum|Průměr|Napájení v mV včetně USB|Režim|Místní čas HHMM nebo rtc|Paměť v % (12.3)|Po uvolnění pauza nebo pokračování mimo režim Teploměr|Vstup do TSUPDATE','Temperature|Minimum|Maximum|Mean|Supply in mV including USB|Mode|Local HHMM or rtc|Storage % (12.3)|Release to pause or resume except in Thermometer mode|Enter TSUPDATE')+
 t('Stisk potvrdí odeznělý alarm. Statistiky vyžadují vzorky a začínají znovu po restartu či změně profilu.','A tap acknowledges a cleared alarm. Statistics require samples and reset on restart or profile change.'))+
 topic('Symboly LCD','LCD symbols',rows('8888|Run|✓|×|PROFILE|PAUS|FULL|rtc (rtr)','Test při startu, °C/°F bliká za provozu|Záznam|Vzorek v mezích|Bliká při prodlevě, svítí při alarmu nebo jeho paměti|Režim při startu nebo změně|Pauza|Plná paměť, uložte data|Čas od zapnutí, měření může pokračovat','Startup test, °C/°F blinks in use|Recording|Sample OK|Flashing during delay, steady for active or latched alarm|Mode on startup or change|Paused|Memory full, save data|Relative time, logging can continue'))+
 topic('Chyby LCD','LCD errors',rows('9901|9902|9903|9904|9905|9906','Kalibrace ADC|Start ADC|Převod ADC|Čidlo mimo rozsah|Chyba paměti, uložte data|Hodiny nedostupné, nastavte čas','ADC calibration|ADC startup|ADC conversion|Sensor out of range|Storage error, save data|Clock unavailable, set time'))],
 ['Nastavení měření','Recording settings',
 topic('Režimy měření','Operating modes',Object.keys(modes).map((k,i)=>'<p><b>'+['LoG','tHr','ALr','bLAC'][i]+' · '+labels[k][lang]+'</b><br>'+modes[k][lang]+'</p>').join(''))+
 topic('Alarmy a paměť','Alarms and memory',t('Zpoždění určuje dobu mimo meze, hystereze návrat do pásma. Plná paměť zastaví záznam nebo přepíše nejstarší stránku. Při výpadku s kompresí mohou chybět až 4 vzorky.','Delay sets time outside limits, hysteresis the return margin. Full memory stops logging or overwrites the oldest page. Power loss during compression can cost 4 samples.'))+
 topic('Profily','Profiles',t('Výchozí hodnoty mění jen návrh. Skryté volby se uloží podle režimu nebo výchozích hodnot. Profily a poznámky zůstávají v prohlížeči. Obnova vyžaduje dvě různé platné verze. Pak disk znovu připojte.','Defaults reset the draft only. Hidden settings use mode values or defaults on save. Profiles and notes stay in browser. Restore needs two distinct valid versions. Remount afterwards.'))+
 topic('Všechny parametry','All settings',fields.map(f=>'<p><code>'+f[0]+'</code> · '+f[2+lang]+'<small>'+spec(f[4])+'</small></p>').join(''))],
 ['Čas a napájení','Clock and power',
 topic('Čas LCD a plán','LCD time and schedule',t('Na kartě Živě uložte plán s CET/CEST pro automatický český čas. Jinak platí pevný UTC_OFFSET. Plán a CSV používají UTC. Místní čas v grafu se řídí PC.','Save the schedule in Live with CET/CEST for Prague or use fixed UTC_OFFSET. CSV and schedules use UTC. Local chart time follows the PC.'))+
 topic('RTC po výměně baterie','RTC after battery replacement',t('Po ztrátě času pomůže čas vytvoření systémové složky ve Windows, pokud vznikne. Na kartě Živě připojte ThermoStick. Chybějící čas nebo odchylku nad 5 s opraví automaticky, pokud to historie dovolí. Při změně času ve 2 h zvolte Nastavit čas.','Windows folder creation time can seed a lost clock if available. Connect ThermoStick in Live to correct missing time or drift over 5 s if history allows. Use Set time during the 02:00 transition hour.'))+
 topic('Baterie a prázdný displej','Battery and blank display',t('Ověřte napájení a režim LCD. Symbol baterie se rozsvítí pod 2,5 V a zhasne při 2,6 V. Samotná baterie značí přerušený zápis pod 2,2 V do návratu na 2,4 V.','Check power and LCD mode. Battery warning below 2.5 V clears at 2.6 V. Battery alone means writes suspended below 2.2 V until 2.4 V.'))+
 topic('Spotřeba','Power modes',t('Na Přehledu klepnutím uložíte jen režim spotřeby. Volba zůstává stejná, USB po 5 s klidu samo usne. PC hledá každých 6 s (NORMAL) či 30 s (ECO). Klepnutí USB probudí hned. PERFORMANCE nespí. USB_LOGGING=NO dovolí měřit po vysunutí.','On Overview, click to save only the power mode. The selection persists. USB sleeps after 5 s idle. PC check every 6 s (NORMAL) or 30 s (ECO). Tap for immediate USB. PERFORMANCE stays awake. USB_LOGGING=NO allows logging after eject.'))],
 ['Graf a data','Chart and data',
 topic('Graf teploty','Temperature graph',t('Kolečkem nebo +/− přibližujte, tažením posouvejte. Klávesa 0 zobrazí vše. Porovnání řadí vzorky za sebou i přes pauzy. Průměr a MKT váží vzorky výřezu stejně.','Scroll or use +/− to zoom, drag to pan. Press 0 to reset. Comparison aligns by sample index even across pauses. Mean and MKT weight visible samples equally.'))+
 topic('Soubory a export','Files and export',rows('DATA.CSV|RANGE.CSV|EVENTS.CSV|STATUS.TXT','Import měření. R = sekundy od zapnutí, E = odhad|Výřez pro tabulky|Historie alarmů při zapnutých událostech|Stav a minima i maxima dat a relace','Import readings. R = seconds since power-up, E = estimate|Selection for spreadsheets|Alarm history if events enabled|Status and min/max for log and session'))+
 topic('Meze v grafu','Chart limits',t('Oranžová označuje dobu po vzorku mimo současné meze do dalšího vzorku. Odhad vynechá mezery delší než 1,5násobek intervalu. Historie používá původní meze i zpoždění. Tisk zahrnuje výřez a všechny události.','Orange marks time after a reading outside current limits until the next sample. Gaps over 1.5 intervals are excluded. History uses original limits and delay. Print includes the selection and all events.'))],
 ['Údržba a obnova','Maintenance and recovery',
 topic('Aktualizace firmwaru','Firmware update',t('V Nastavení připojte ThermoStick. Vyberte důvěryhodný soubor z PC, klikněte na Aktualizovat a povolte přenos do TSUPDATE. USB neodpojujte. CRC neověřuje autora.','Connect ThermoStick in Settings. Choose a trusted file on the PC, click Update and allow transfer to TSUPDATE. Keep USB connected. CRC does not verify authorship.')+
 rows('FIRMWARE.BIN|LOADER.BIN|UPd / U042|donE / Err','Aplikace přes bLdb|Zavaděč B přes bLdA|Přenos / 42 %|Hotovo / chyba','Application via bLdb|Stage B via bLdA|Transfer / 42%|Done / error'))+
 topic('Obnova TSUPDATE','TSUPDATE recovery',t('Po přerušení otevřete START.HTM na TSUPDATE a vyberte soubor znovu. Držte tlačítko 10 s pro B, pusťte a držte dalších 10 s pro A. Krátkým stiskem se vraťte, pokud je obraz platný.','After interruption open START.HTM on TSUPDATE and reselect the file. Hold 10 s for B, release and hold 10 s for A. Tap to return if the image is valid.'))+
 topic('Diagnostika a smazání dat','Diagnostics and erasure',t('Na kartě Živě uložíte stav zařízení do DEVICE.JSON. Restart zachová profil a historii. Před smazáním v Údržbě zálohujte CSV. Smažou se měření i události. Záznam čeká na ruční start.','Live exports snapshot and latest readings to DEVICE.JSON. Restart keeps settings and history. Back up CSV before clearing readings and events. Restart logging manually.'))]
 ].map((a,i)=>'<article><h2><i>0'+(i+1)+'</i>'+a[lang]+'</h2>'+a[2]+'</article>').join('');
 const input=$('findGuide'),fold=s=>s.toLowerCase().normalize('NFD').replace(/[\u0300-\u036f]/g,'');
 input.oninput=()=>{
  const q=fold(input.value.trim());
  let found=0;
  for(const a of g.querySelectorAll('article')){
   let count=0;
   for(const d of a.querySelectorAll('details')){
    d.hidden=!fold(a.firstChild.textContent+' '+d.textContent).includes(q);
    if(!d.hidden)count++;
    d.open=!!q&&!d.hidden
   }
   a.hidden=!count;found+=count
  }
  g.querySelector('p[role]').hidden=!!found
 }
}
