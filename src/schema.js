const schema=[
['Zařízení','Device'],
['NAME','ThermoStick_01','Název zařízení','Device name','text'],
['UNIT','C','Jednotka displeje','Display unit',['C','F']],
['UTC_OFFSET','+01:00','Posun vůči UTC','UTC offset','zone'],
['Měření','Recording'],
['MODE','LOGGER','Provozní režim','Operating mode',['LOGGER','THERMOMETER','MONITOR','BLACKBOX']],
['INTERVAL','60','Interval měření (s)','Sample interval (s)',[1,86400]],
['OFFSET','0','Korekce (°C)','Correction (°C)',[-10,10,1]],
['AUTO_START','NO','Automatický start','Automatic start',true],
['RESUME','YES','Pokračovat po výpadku','Resume after power loss',true],
['Paměť','Storage'],
['MEMORY_MODE','CIRCULAR','Při zaplnění paměti','When memory fills',['CIRCULAR','STOP']],
['EVENT_LOG','YES','Záznam událostí','Record events',true],
['Teplotní alarmy','Temperature alarms'],
['ALARM','YES','Zapnout alarmy','Enable alarms',true],
['ALARM_LOW','2','Dolní mez (°C)','Low limit (°C)',[-50,100,1]],
['ALARM_HIGH','8','Horní mez (°C)','High limit (°C)',[-50,100,1]],
['ALARM_DELAY','300','Zpoždění (s)','Delay (s)',[0,86400]],
['HYSTERESIS','0.5','Hystereze (°C)','Hysteresis (°C)',[0,20,1]],
['ALARM_LATCH','YES','Ponechat indikaci alarmu','Latch alarm indication',true],
['Displej a napájení','Display and power'],
['DISPLAY','ALWAYS','Displej','Display',['ALWAYS','BUTTON','OFF']],
['DISPLAY_TIMEOUT','15','Doba po stisku (s)','Button timeout (s)',[1,3600]],
['DISPLAY_INTERVAL','5','Obnova displeje (s)','Refresh interval (s)',[1,3600]],
['DISPLAY_ROTATE','NO','Střídat údaje','Rotate readings',true],
['POWER_MODE','NORMAL','Spotřeba','Power mode',['NORMAL','ECO','PERFORMANCE']],
['USB','USB'],
['USB_LOGGING','YES','Měřit při připojení','Log while connected',true],
['CSV_SEPARATOR','SEMICOLON','Oddělovač polí CSV','CSV field separator',['SEMICOLON','COMMA','TAB']],
['DECIMAL_SEPARATOR','COMMA','Desetinný oddělovač CSV','CSV decimal separator',['DOT','COMMA']]
];
const labels={YES:['Ano','Yes'],NO:['Ne','No'],C:['°C','°C'],F:['°F','°F'],LOGGER:['Záznamník','Logger'],THERMOMETER:['Teploměr','Thermometer'],MONITOR:['Hlídání mezí','Monitor'],BLACKBOX:['Černá skříňka','Black box'],CIRCULAR:['Přepsat nejstarší','Overwrite oldest'],STOP:['Zastavit','Stop'],ALWAYS:['Trvale','Always on'],BUTTON:['Po stisku','On button press'],OFF:['Vypnuto','Off'],NORMAL:['Automatická · USB / ECO','Automatic · USB / Eco'],ECO:['Úsporná','Eco'],PERFORMANCE:['Vysoký výkon','Performance'],SEMICOLON:['Středník','Semicolon'],COMMA:['Čárka','Comma'],DOT:['Tečka','Period'],TAB:['Tabulátor','Tab']};
const fields=schema.filter(f=>f.length>2),defaults=()=>Object.fromEntries(fields.map(f=>f.slice(0,2)));
let lang=0,values=defaults(),page=0;
const t=(cs,en)=>lang?en:cs,choices=a=>a===true?['YES','NO']:Array.isArray(a)&&typeof a[0]==='string'?a:null;
function spec(a){
 if(choices(a))return choices(a).map(k=>k+' ('+labels[k][lang]+')').join(', ');
 if(a==='text')return '1–24 '+t('znaků','characters')+' A–Z a–z 0–9 _ -';
 if(a==='zone')return '±HH:MM (−12:00 … +14:00)';
 return a[0]+' … '+a[1]+(a[2]?t(', krok 0.1',', step 0.1'):t(', celé číslo',', integer'));
}
const modes={
 LOGGER:['Ukládá teplotu v nastaveném intervalu. Při zaplnění paměti záznam zastaví nebo přepíše nejstarší vzorky. Alarmy jsou volitelné.','Saves temperature at the selected interval. When memory fills, recording stops or overwrites the oldest samples. Alarms are optional.'],
 THERMOMETER:['Ukazuje aktuální teplotu bez ukládání historie a bez alarmů. Interval měření určuje, jak často vznikne nová hodnota.','Shows the current temperature without history or alarms. The sample interval determines how often a new reading is taken.'],
 MONITOR:['Hlídá dolní a horní mez. Po překročení meze po stanovenou dobu vyhlásí alarm. Může ukládat události místo pravidelných vzorků.','Checks the low and high limits. An alarm triggers when a reading stays outside the limits for the specified delay. It can log events instead of regular samples.'],
 BLACKBOX:['Průběžně přepisuje nejstarší vzorky. Při alarmu uloží ještě 12 vzorků a zastaví záznam. Podržením tlačítka se znovu aktivuje. Alarmy a kruhová paměť jsou v tomto režimu vždy zapnuté.','Continuously overwrites the oldest samples. An alarm keeps the preceding history and 12 more samples, then stops. Hold the button to rearm. Alarms and circular storage are always enabled in this mode.']
};
const alarmFields=['ALARM_LOW','ALARM_HIGH','ALARM_DELAY','HYSTERESIS','ALARM_LATCH'];
function active(k,v){
 const simple=v.MODE==='THERMOMETER';
 if(k==='DISPLAY_TIMEOUT')return v.DISPLAY==='BUTTON';
 if(['DISPLAY_INTERVAL','DISPLAY_ROTATE'].includes(k))return v.DISPLAY!=='OFF';
 if(k==='ALARM'||k==='MEMORY_MODE')return v.MODE==='LOGGER';
 if(alarmFields.includes(k))return !simple&&(v.MODE!=='LOGGER'||v.ALARM==='YES');
 if(['AUTO_START','RESUME','EVENT_LOG'].includes(k))return !simple;
 if(['CSV_SEPARATOR','DECIMAL_SEPARATOR'].includes(k))return !simple&&(v.MODE!=='MONITOR'||v.EVENT_LOG==='YES');
 return true;
}
function effective(v){
 const out={...v}, base=defaults();
 for(const [k] of fields)if(!active(k,v))out[k]=base[k];
 if(v.MODE==='THERMOMETER')Object.assign(out,{ALARM:'NO',EVENT_LOG:'NO',RESUME:'NO'});
 return out;
}
function errors(v){
 let e=[];
 for(let [k,d,c,b,a] of fields){
  let x=v[k],ok=false;
  if(typeof x==='string'){
   if(choices(a))ok=choices(a).includes(x);
   else if(a==='text')ok=/^[A-Za-z0-9_-]{1,24}$/.test(x);
   else if(a==='zone')ok=/^[+-]\d\d:[0-5]\d$/.test(x)&&(+x.slice(1,3)*60+ +x.slice(4))<=(x[0]==='+'?840:720);
   else ok=(a[2]?/^-?\d+(\.\d)?$/:/^\d+$/).test(x)&&x.length<=8&&+x>=a[0]&&+x<=a[1];
  }
  if(!ok)e.push(k+' — '+spec(a));
 }
 if(+v.ALARM_LOW>=+v.ALARM_HIGH)e.push(t('Dolní mez musí být nižší než horní.','Low limit must be below high limit.'));
 else if(Math.round(v.HYSTERESIS*10)*2>=Math.round(v.ALARM_HIGH*10)-Math.round(v.ALARM_LOW*10))e.push(t('Dvojnásobek hystereze musí být menší než rozdíl mezí.','Twice the hysteresis must be smaller than the gap between limits.'));
 if(v.CSV_SEPARATOR===v.DECIMAL_SEPARATOR)e.push(t('Čárku nelze použít jako oba oddělovače CSV.','Choose two different CSV separators.'));
 return e;
}
function config(){
 const out=effective(values);
 let lines=['# ThermoStick 2.2.3 | '+t('Návrh konfigurace','Configuration draft'),'# '+t('Uložte jako CONFIG.TXT v UTF-8. Používejte desetinnou tečku.','Save as CONFIG.TXT in UTF-8. Use a decimal point.')];
 for(let f of schema){
  if(f.length===2){lines.push('','# === '+f[lang]+' ===');continue}
  let [k,d,c,b,a]=f;lines.push('# '+t(c,b)+' | '+spec(a)+' | '+t('výchozí','default')+' '+d,k+'='+out[k]);
 }
 return lines.join('\r\n')+'\r\n';
}
function parse(text){
 let v=Object.create(null),known=defaults();
 text.replace(/^\uFEFF/,'').split(/\r?\n/).forEach((raw,i)=>{
  let l=raw.trim();if(!l||l.startsWith('#'))return;
  let m=/^([A-Z_]+)\s*=\s*(.*)$/.exec(l);
  if(!m||!Object.hasOwn(known,m[1])||Object.hasOwn(v,m[1]))throw Error(t('Neplatný, neznámý nebo opakovaný klíč na řádku ','Invalid, unknown or duplicate key on line ')+(i+1));
  v[m[1]]=m[2].trim();
 });
 let e=errors(v);if(e.length)throw Error(e.join('\n'));return v;
}
