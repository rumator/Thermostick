const $=id=>document.getElementById(id),put=(id,s)=>$(id).textContent=s;
function download(name,data){
 const a=document.createElement('a');a.href=URL.createObjectURL(new Blob([data],{type:'text/plain;charset=utf-8'}));a.download=name;a.click();setTimeout(()=>URL.revokeObjectURL(a.href),3000);
}
function refresh(){
 if($('simple'))put('simple',basic?t('Pokročilé','Advanced'):t('Zjednodušit','Simple'));
 if(basic)put('intro',t('1. Zadejte název. 2. Zvolte režim, interval a alarmy. 3. Zkontrolujte CONFIG.TXT a uložte nastavení.','1. Name the device. 2. Choose mode, interval and alarms. 3. Review CONFIG.TXT and save settings.'));
 else put('intro',t('Meze a korekce jsou vždy v °C.','Limits and correction always use °C.'));
 for(const [k] of fields){
  const x=$(k);x.disabled=!active(k,values);x.parentElement.hidden=x.disabled||hiddenField(k);
 }
 setup();
 for(const group of $('fields').children)group.hidden=!group.querySelector('label:not([hidden])');
 $('modeHelp').hidden=hiddenField('MODE');put('modeHelp',modes[values.MODE][lang]);
 let e=errors(effective(values));put('error',e.join('\n'));$('save').disabled=!!e.length;$('preview').hidden=!!e.length;put('preview',e.length?'':config());
}
function form(){
 let box=$('fields'),group;box.replaceChildren();
 for(let f of schema){
  if(f.length===2){group=document.createElement('fieldset');group.innerHTML='<legend>'+f[lang]+'</legend>';box.append(group);continue}
  let [k,d,c,b,a]=f,opts=choices(a),label=document.createElement('label'),x=document.createElement(opts?'select':'input');
  if(opts)for(let key of opts)x.add(new Option(labels[key][lang],key));
  x.id=k;x.value=values[k];x.title=spec(a);x.spellcheck=false;
  x.oninput=()=>{values[k]=Array.isArray(a)&&a[2]===1?x.value.replace(',','.'):x.value;put('notice','');refresh()};
  label.append(t(c,b),x);group.append(label);
  if(k==='MODE'){
   const help=document.createElement('p');help.id='modeHelp';help.setAttribute('aria-live','polite');
   x.setAttribute('aria-describedby',help.id);group.append(help);
  }
 }
 refresh();
}
function show(i){
 if(!i && page===1 && recording){page=0;windowStart=zoomLevel=0;render();return}
 page=i;['home','config','manual','online'].forEach((id,j)=>{$(id).hidden=i!==j;document.querySelector('nav').children[j].setAttribute('aria-pressed',String(i===j))});
}
let notices=null,deviceStatus='';
let windowStart=0,zoomLevel=0,recording=null;
function decodeStamp(s){
 if(/^R[0-9A-F]{3}[0-9A-Z]{6}$/.test(s))return [parseInt(s.slice(4),36),s.slice(0,4)];
 const estimate=/^E0[\dA-F]{8}$/.test(s);
 if(!estimate&&!/^\d{10}$/.test(s))throw Error();
 const v=estimate?parseInt(s.slice(1),16):Number(s);
 if(v>4294967295)throw Error();
 return [v,estimate?'E':''];
}
function stampText(n,tag,full){
 if(tag.startsWith('R'))return tag+' +'+n+' s';
 const date=new Date(n*1000);
 const iso=new Date(n*1000-(localTime?date.getTimezoneOffset()*60000:0)).toISOString();
 return (tag?'≈ ':'')+(full?iso.slice(0,19).replace('T',' ')+(localTime?' LT':' UTC'):iso.slice(11,19));
}
function readData(text){
 const lines=text.replace(/^\uFEFF/,'').trimEnd().split(/\r?\n/);
 const match=/^unix_utc_s([;,\t])temp__C$/.exec(lines.shift());
 if(!match||!lines.length||lines.length>124362)throw Error();
 const times=[],samples=[],tags=[];
 for(const line of lines){
  const pair=line.split(match[1]);
  if(pair.length!==2||!/^[+-]\d{4}[.,]\d$/.test(pair[1]))throw Error();
  const [stamp,tag]=decodeStamp(pair[0]),sample=Math.round(Number(pair[1].replace(',','.'))*10);
  if(stamp>4294967295||sample< -32768||sample>32767||(times.length&&tag===tags.at(-1)&&stamp<=times.at(-1)))throw Error();
  tags.push(tag);times.push(stamp);samples.push(sample);
 }
 return {times,samples,tags};
}
function readEvents(text){
   const lines=text.trimEnd().split(/\r?\n/);
   const sep=/^unix_utc_s([;,\t])event___\1temp_C$/.exec(lines.shift());
   if(!sep||lines.length>96)throw Error();
   return lines.map(line=>{
    const a=line.split(sep[1]),kind=a[1]?.trim();
    if(a.length!==3||!['HIGH','LOW','RECOVERY'].includes(kind)||!/^[+-]\d{3}[.,]\d$/.test(a[2]))throw Error();
    return [stampText(...decodeStamp(a[0]),true),kind,Math.round(Number(a[2].replace(',','.'))*10)];
   });
}
function loadPlot(data){
 recording=data;windowStart=zoomLevel=0;render();
}

function render(){
 document.documentElement.lang=lang?'en':'cs';
 ['cs','en'].forEach((k,i)=>$(k).setAttribute('aria-pressed',String(i===lang)));
 put('banner',t('Ukázkový graf · Pro vlastní data načtěte DATA.CSV z disku.','Example chart · Load DATA.CSV from the drive for your own readings.'));
 let nav=document.querySelector('nav');nav.replaceChildren();
 [t('Přehled','Overview'),t('Nastavení','Settings'),t('Návod','Guide'),t('Živě','Live')].forEach((n,i)=>{let b=document.createElement('button');b.textContent=n;b.onclick=()=>show(i);nav.append(b)});
 const samples=recording?.samples||[37,41,38,47,44,50,45,55,52,65,58,62,50,51,42,45,39,50,48,57,51,54,49,46,48];
 const temp=n=>(n/10).toFixed(1).replace('.',t(',','.'));
 const last=samples.length-1,spans=[last];
 if(!recording)spans.push(12,6,2);
 else while(spans.at(-1)>2)spans.push(Math.max(2,Math.floor(spans.at(-1)/2)));
 const ext=(arr,fn)=>arr.reduce((a,b)=>fn(a,b));
 const lo=Math.min(ext(samples,Math.min),compare?ext(compare.samples,Math.min):Infinity),hi=Math.max(ext(samples,Math.max),compare?ext(compare.samples,Math.max):-Infinity);
 zoomLevel=Math.min(zoomLevel,spans.length-1);
 const span=()=>spans[zoomLevel],end=()=>windowStart+span();
 const x=i=>last?590*(i-windowStart)/span():590;
 const sy=v=>hi===lo?70:110-85*(v-lo)/(hi-lo),y=i=>recording?sy(samples[i]):115-(samples[i]-30)*2.25;
 const clamp=(n,lo,hi)=>Math.max(lo,Math.min(hi,n));
 function time(i,full=false){
  if(recording){
   const j=Math.round(i);
   return stampText(recording.times[j],recording.tags[j],full);
  }
  const m=360+i*15;
  return String(Math.floor(m/60)).padStart(2,'0')+':'+String(m%60).padStart(2,'0');
 }
 $('home').innerHTML='<div class="hero"><div><small>'+t('Ukázka měření','Sample reading')+'</small><div class="temp">'+temp(samples.at(-1))+' °C</div><small>ThermoStick_01 · 12:00</small></div><div class="plot"><div id="chart" tabindex="0" role="slider" aria-label="'+t('Čas a teplota','Time and temperature')+'" aria-valuemin="0" aria-valuemax="'+(samples.length-1)+'"><output id="tip" hidden></output><svg viewBox="0 0 600 145"  width="100%" aria-hidden="true"><defs><linearGradient id="fill" x2="0" y2="1"><stop stop-color="#87e9bc" stop-opacity=".38"/><stop offset="1" stop-color="#87e9bc" stop-opacity="0"/></linearGradient></defs><path d="M0 25H590M0 70H590M0 115H590" stroke="#39615b" stroke-dasharray="4 5"/><rect id="band" fill="#22a889" opacity=".23" width="590"/><path id="secondLine" fill="none" stroke="#77c8ff" stroke-width="2"/><path id="area" fill="url(#fill)"/><path id="line" fill="none" stroke="#94ebbb" stroke-width="4" stroke-linejoin="round"/><path id="outside" fill="none" stroke="#ff9475" stroke-width="4" stroke-linecap="round"/><circle id="edge" cx="590" r="6" fill="#ffce76"/><g id="marker" visibility="hidden"><path d="M0 10V115" stroke="#ffce76" stroke-dasharray="4 3" stroke-width="2"/><circle id="point" r="7" stroke="#103c3b" stroke-width="3" fill="#ffce76"/></g><g fill="#c6e5d7" font-size="16"><text id="firstTime" y="142"></text><text id="midTime" x="295" text-anchor="middle" y="142"></text><text id="lastTime" x="590" text-anchor="end" y="142"></text></g></svg></div><div class="tools"><button id="earlier">←</button><button id="later">→</button><button id="out">−</button><b id="scale"></b><button id="in">+</button><button id="all">'+t('Celý záznam','Full range')+'</button></div><small>'+t('Kolečkem měníte měřítko, tažením posouváte čas.','Scroll to zoom and drag to move through time.')+'</small></div></div><div id="period" aria-live="polite"></div><div id="limits"></div><div class="cards">'+['Minimum',t('Průměr','Average'),'Maximum'].map((k,i)=>'<article><small>'+k+'</small><strong id="stat'+i+'"></strong></article>').join('')+'</div><article><h2>'+t('Jak začít','Getting started')+'</h2><p>'+t('Vyberte režim měření a upravte limity. Nastavení si můžete uložit do souboru a příště ho načíst zpět.','Choose a recording mode and adjust limits. Save your settings to a file and load it again later.')+'</p><div class="row"><button id="go" class="primary">'+t('Nastavit měření','Configure recording')+'</button><button id="help">'+t('Otevřít návod','Read guide')+'</button></div></article>';
 const files=document.createElement('div');files.className='actions';
 files.innerHTML='<button id="dataOpen">'+t('Načíst DATA.CSV','Open DATA.CSV')+'</button><input id="dataFile" type="file" accept=".csv" hidden><span role="alert" id="dataError"></span>';
 $('home').querySelector('.cards').after(files);
 const open=document.createElement('button'),input=document.createElement('input');
 open.id='eventsOpen';open.textContent=t('Načíst EVENTS.CSV','Open EVENTS.CSV');
 input.type='file';input.id='eventsFile';input.accept='.csv';input.hidden=true;
 files.append(open,input);open.onclick=()=>input.click();
 input.onchange=async()=>{
  const f=input.files[0];if(!f)return;
  try{
   if(f.size>8192)throw Error();
   notices=readEvents(await f.text());
   render();
  }catch{put('dataError',t('Neplatný soubor událostí.','Invalid event file.'));input.value=''}
 };
 if(notices){
  const panel=document.createElement('article');panel.id='events';
  const kinds={LOW:t('Pod mezí','Low'),HIGH:t('Nad mezí','High'),RECOVERY:t('Návrat do pásma','Recovery')};
  panel.innerHTML='<h2>'+t('Historie alarmů','Alarm history')+' · '+notices.length+'</h2><small>EVENTS.CSV · UTC / R / ≈</small>';
  for(const [stamp,kind,n] of [...notices].reverse()){
   const row=document.createElement('div');row.className='eventRow';
   for(const v of [stamp,kinds[kind],temp(n)+' °C']){const el=document.createElement('span');el.textContent=v;row.append(el)}
   panel.append(row);
  }
  $('home').querySelector('.cards').after(panel);
 }
 $('dataOpen').onclick=()=>$('dataFile').click();
 $('dataFile').onchange=async e=>{
  const file=e.target.files[0];if(!file)return;
  try{
   if(file.size>2500000)throw Error();
   const custom=readData(await file.text());deviceStatus='';notices=null;compare=null;runStarts.clear();loadPlot(custom);
  }catch{put('dataError',t('CSV je prázdné nebo má neplatný formát.','Empty or invalid CSV file.'));e.target.value=''}
 };
 if(recording){
  put('banner',t('Načteno ze souboru DATA.CSV · Čas v UTC. Rozestupy bodů odpovídají pořadí vzorků.','Loaded from DATA.CSV · UTC time. Points are spaced by sample index.'));
  if(localTime)put('banner',t('Místní čas','Local time'));
  if(recording.tags.some(Boolean))put('banner',t('R = sekundy od zapnutí · ≈ = dopočítaný čas UTC','R = seconds since power-up · ≈ = estimated UTC'));
  const meta=document.querySelectorAll('.hero>div:first-child small');
  meta[0].textContent=t('Poslední vzorek','Last sample');meta[1].textContent=time(last,true);
  const demo=document.createElement('button');demo.textContent=t('Zpět na ukázku','Use sample data');
  demo.onclick=()=>loadPlot(null);if(!window.tsSnapshot)files.append(demo);
 }
 const chart=$('chart'),tip=$('tip'),marker=$('marker');
 let index=end(),drag=null;
 function selectPoint(i){
  index=clamp(i,windowStart,end());
  const label=time(index,true)+' · '+temp(samples[index])+' °C';
  chart.setAttribute('aria-valuenow',index);
  chart.setAttribute('aria-valuetext',label);
  marker.setAttribute('visibility','visible');
  marker.setAttribute('transform','translate('+x(index)+' 0)');
  $('point').setAttribute('cy',y(index));
  tip.textContent=label;tip.hidden=false;
  tip.style.left=Math.max(0,Math.min(chart.clientWidth-tip.offsetWidth,chart.clientWidth*x(index)/600-tip.offsetWidth/2))+'px';
  tip.style.top=(y(index)/145*100)+'%';
 }
 function hide(){tip.hidden=true;marker.setAttribute('visibility','hidden')}
 function draw(start){
  windowStart=clamp(Math.round(start),0,last-span());
  const part=samples.slice(windowStart,end()+1);
  let path='';
  const stride=Math.max(1,Math.ceil(part.length/700));
  for(let i=windowStart;i<=end();i+=stride){
   let low=i,high=i;
   for(let j=i+1;j<Math.min(i+stride,end()+1);j++){
    if(samples[j]<samples[low])low=j;
    if(samples[j]>samples[high])high=j;
   }
   for(const j of new Set([i,low,high,Math.min(i+stride-1,end())].sort((a,b)=>a-b)))
    path+=(path?'L':'M')+x(j).toFixed(2)+' '+y(j).toFixed(2);
  }
  const low=Math.round(+values.ALARM_LOW*10),high=Math.round(+values.ALARM_HIGH*10);
  let red='',seconds=0,unknown=0;
  if(recording && effective(values).ALARM==='YES' && values.MODE!=='THERMOMETER' && !errors(effective(values)).length){
   const out=i=>samples[i]<low||samples[i]>high;
   for(let i=windowStart;i<end();i++){
    if(runStarts.has(i+1)||recording.tags[i]!==recording.tags[i+1])continue;
    const dt=recording.times[i+1]-recording.times[i];
    if(dt>+values.INTERVAL*1.5){unknown+=dt;continue}
    if(!out(i))continue;
    seconds+=dt;
    red+='M'+x(i).toFixed(2)+' '+y(i).toFixed(2)+'L'+x(i+1).toFixed(2)+' '+y(i+1).toFixed(2);
   }
   put('limits',t('Odhad mimo aktuální meze ','Estimate outside current limits ')+temp(low)+' – '+temp(high)+' °C · '+seconds+' s · '+t('vynechané mezery ','excluded gaps ')+unknown+' s');
  }
  $('outside').setAttribute('d',red);
  if(recording){
   analyse(part,windowStart,end(),temp);
   if(compare){
    let d='';
    for(let i=windowStart;i<=end()&&i<compare.samples.length;i+=stride)d+=(d?'L':'M')+x(i)+' '+sy(compare.samples[i]);
    $('secondLine').setAttribute('d',d);
   }
   if(effective(values).ALARM==='YES'&&high>low){
    let top=clamp(sy(high),5,115);
    $('band').setAttribute('y',top);$('band').setAttribute('height',Math.max(0,clamp(sy(low),5,115)-top));
   }
  }
  $('line').setAttribute('d',path);
  $('area').setAttribute('d',path+'V120H0Z');
  $('edge').setAttribute('cy',y(end()));
  put('firstTime',last?time(windowStart):'');put('midTime',span()>1?time(windowStart+span()/2):'');put('lastTime',time(end()));
  put('period',t('Statistiky za období ','Statistics for ')+time(windowStart,true)+' – '+time(end(),true)+' · '+part.length+t(part.length===3?' vzorky':' vzorků',' samples'));
  [ext(part,Math.min),part.reduce((a,b)=>a+b)/part.length,ext(part,Math.max)].forEach((v,i)=>put('stat'+i,temp(v)+' °C'));
  put('scale',(last?Number((last/span()).toFixed(1)):1)+'×');
  $('earlier').disabled=!windowStart;$('later').disabled=end()===last;
  $('out').disabled=$('all').disabled=!zoomLevel;$('in').disabled=zoomLevel===spans.length-1;
  chart.classList.toggle('zoomed',!!zoomLevel);
  chart.setAttribute('aria-valuemin',windowStart);chart.setAttribute('aria-valuemax',end());
  selectPoint(index);hide();
 }
 function zoom(step,at=.5){
  const next=clamp(zoomLevel+step,0,spans.length-1);
  if(next===zoomLevel)return;
  const anchor=windowStart+at*span();
  zoomLevel=next;draw(anchor-at*span());
 }
 function fraction(e){
  const rect=chart.getBoundingClientRect();
  return (e.clientX-rect.left)/rect.width*600/590;
 }
 function pick(e){selectPoint(Math.round(windowStart+fraction(e)*span()))}
 function pan(d){draw(windowStart+d*Math.max(1,Math.floor(span()/3)))}
 for(const [id,title,action] of [
  ['earlier',t('Dřívější čas','Earlier'),()=>pan(-1)],
  ['later',t('Pozdější čas','Later'),()=>pan(1)],
  ['out',t('Oddálit','Zoom out'),()=>zoom(-1)],
  ['in',t('Přiblížit','Zoom in'),()=>zoom(1)],
  ['all',t('Celý záznam','Full range'),()=>zoom(-spans.length)]
 ]){
  $(id).title=title;$(id).setAttribute('aria-label',title);$(id).onclick=action;
 }
 chart.onwheel=e=>{
  if(e.ctrlKey||e.metaKey||!e.deltaY||drag)return;
  const step=Math.sign(-e.deltaY);
  if(!zoomLevel&&step<0)return;
  e.preventDefault();zoom(step,clamp(fraction(e),0,1));pick(e);
 };
 chart.onpointerdown=e=>{
  if(!e.isPrimary||e.button!==0)return;
  drag={range:e.shiftKey,id:e.pointerId,x:fraction(e),start:windowStart};chart.setPointerCapture(e.pointerId);pick(e);
 };
 chart.onpointermove=e=>{
  if(!e.isPrimary)return;
  if(drag&&!drag.range&&drag.id===e.pointerId){
   const start=clamp(Math.round(drag.start+(drag.x-fraction(e))*span()),0,last-span());
   if(windowStart!==start)draw(start);
  }
  pick(e);
 };
 function range(a,b){
  const n=b-a;if(!n){draw(a);selectPoint(a);return;}
  if(!spans.includes(n))spans.push(n);
  spans.sort((x,y)=>y-x);zoomLevel=spans.indexOf(n);draw(a);
 }
 chart.onpointerup=e=>{
  if(drag?.range){
   const a=clamp(Math.round(windowStart+drag.x*span()),windowStart,end());pick(e);
   range(Math.min(a,index),Math.max(a,index));
  }
 };
 chart.onlostpointercapture=()=>{drag=null};
 chart.onpointerleave=e=>{if(e.pointerType!=='touch'&&!drag)hide()};
 chart.onblur=chart.onpointercancel=()=>{drag=null;hide()};
 chart.onfocus=()=>selectPoint(index);
 chart.onkeydown=e=>{
  if(e.key==='Escape')return hide();
  const action={'+':'in','=':'in','-':'out','0':'all',PageUp:'earlier',PageDown:'later'}[e.key];
  if(action){e.preventDefault();$(action).click();selectPoint(index);return}
  const next={ArrowLeft:index-1,ArrowRight:index+1,ArrowUp:index+1,ArrowDown:index-1,Home:windowStart,End:end()}[e.key];
  if(next!==undefined){e.preventDefault();selectPoint(next)}
 };
 if(recording){
  analytics(files);
  const el=document.createElement('select');
  el.id='sessions';el.add(new Option(t('Souvislé úseky','Continuous runs'),''));
  let a=0;
  for(let i=1;i<=samples.length;i++){
   if(i===samples.length||runStarts.has(i)||recording.tags[i]!=recording.tags[i-1]||recording.times[i]-recording.times[i-1]>1.5*values.INTERVAL){
    el.add(new Option(time(a,true)+' · '+(i-a),a+','+(i-1)));a=i;
   }
  }
  el.onchange=()=>{if(el.value)range(...el.value.split(',').map(Number));else zoom(-spans.length)};
  files.append(el);
  files.append(t('Shift + tažení vybere výřez','Shift + drag to select'));
 }
 draw(windowStart);
 $('go').onclick=()=>show(1);$('help').onclick=()=>show(2);
 put('settings',t('Nastavení měření','Recording settings'));
 put('import',t('Načíst CONFIG.TXT','Load CONFIG.TXT'));put('reset',t('Výchozí hodnoty','Reset draft'));
 put('how',t('Stáhněte soubor a uložte ho do kořenové složky USB. Pozor na příponu (1) v názvu.','Download the file and save it at the root of the USB drive. Remove any (1) suffix.'));
 put('save',t('Stáhnout CONFIG.TXT','Download CONFIG.TXT'));put('clock',t('Vytvořit TIME.TXT','Create TIME.TXT'));
 put('utc',t('Použije aktuální čas počítače v UTC. Pro nastavení hodin soubor zkopírujte na disk a vysuňte ho.','Uses the computer clock in UTC. Copy the file to the drive and eject to apply it.'));
 put('offline',t('Funguje bez internetu','Works offline'));put('notice','');
 const svc=$('service');
 svc.innerHTML='<h2>'+t('Údržba přes USB','USB maintenance')+'</h2><p>'+t('Zkopírujte vždy jen jeden soubor na disk a bezpečně vysuňte. Změnu názvu zobrazíte krátkým stiskem. Smazání všech měření a událostí nebo vstup do aktualizace potvrďte do 30 sekund podržením na 2 s. Před smazáním uložte CSV.','Copy one file at a time to the drive and safely eject. Tap to see the new label. Confirm removal of all readings and events or entry to the updater within 30 seconds by holding for 2 s. Back up CSV files before clearing.')+'</p>';
 function action(parent,id,name,fn){const b=document.createElement('button');b.id=id;b.textContent=name;b.onclick=fn;parent.append(b)}
 action(svc,'calibrate',t('Spočítat korekci','Calculate correction'),()=>{
  const number=label=>{const s=prompt(label)?.trim().replace(',','.');return s?Number(s):NaN};
  const a=number(t('Zobrazená teplota v °C','Displayed reading in °C'));if(!Number.isFinite(a))return;
  const b=number(t('Referenční teplota v °C','Reference reading in °C'));
  const v=Number(values.OFFSET)+b-a;
  if(!Number.isFinite(v)||Math.abs(v)>10)return alert(t('Neplatná korekce','Invalid correction'));
  values.OFFSET=v.toFixed(1);form();$('OFFSET').focus();
 });
 action(svc,'label','LABEL.TXT',()=>{
  const name=prompt(t('Název disku, 1–11 znaků','Drive label, 1–11 characters'))?.trim().toUpperCase();
  if(name && /^[A-Z0-9_-]{1,11}$/.test(name)&&name!=='TSUPDATE')download('LABEL.TXT',name);
  else if(name)alert('A–Z, 0–9, _, - · 1–11');
 });
 action(svc,'update','UPDATE.TXT',()=>download('UPDATE.TXT','USB-UPDATER'));
 action(svc,'erase',t('Smazat historii · CLEAR.TXT','Clear history · CLEAR.TXT'),()=>{
  if(confirm(t('Stáhnout příkaz k nevratnému smazání historie?','Download a command to permanently erase history?')))download('CLEAR.TXT','ERASE-THERMOSTICK')
 });
 if(recording)action(files,'report',t('Tisk / Uložit PDF','Print / Save PDF'),()=>window.print());
 if(window.tsSnapshot&&!recording){
  for(const el of document.querySelectorAll('.hero,.cards,#period'))el.hidden=true;
  put('banner',t('Zatím žádná měření.','No readings yet.'));
 }
 let guide=[
 ['Živě přes USB','Live USB','V Chrome nebo Edge povolte HID na kartě Živě. Otevřete START.HTM z připojeného teploměru. Plán používá UTC. Komprese může při výpadku ztratit až 4 vzorky. Pod 2,2 V se zápis přeruší do 2,4 V.','Open START.HTM from the connected device. Allow HID in Live (Chrome or Edge). Schedules use UTC. Power loss may cost 4 compressed readings. Logging stops below 2.2 V until 2.4 V.'],
 ['RTC · Windows','RTC · Windows','Po ztrátě času se použije čas vytvoření systémové složky, pokud ji Windows zapíše. UTC_OFFSET musí odpovídat PC včetně letního času. Živě po připojení HID opraví chybějící čas nebo odchylku nad 5 s, pokud to historie dovolí.','After clock loss, Windows folder creation time is used if available. Match UTC_OFFSET to the PC including daylight saving. Live HID corrects missing time or drift over 5 s on connection if history permits.'],
 ['Po výměně baterie','After replacing the battery','R značí sekundy od zapnutí. Pro dopočet UTC poslední relace zkopírujte nový TIME.TXT, vysuňte a klepněte. Odhad ≈ závisí na době přenosu. Starší relace bez času zůstávají relativní.','R counts seconds since power-up. Copy a fresh TIME.TXT, eject and tap to estimate UTC for the last session. ≈ includes transfer delay. Older untimed sessions stay relative.'],
 ['Automatická spotřeba','Automatic power','NORMAL s aktivním PC zapne displej trvale. Po asi 5 s bez komunikace přejde do ECO. ECO respektuje nastavení displeje i s PC, PERFORMANCE nepoužívá hluboký spánek. Nabíječku bez dat nelze odlišit od baterie. Při USB_LOGGING=NO se po vysunutí může měření obnovit i s kabelem.','NORMAL keeps the display on with an active PC and enters Eco after about 5 s of inactivity. ECO respects display settings even with a PC. PERFORMANCE skips deep sleep. A charger looks like battery power. With USB_LOGGING=NO sampling may resume after eject while plugged in.'],
 ['LCD · Hlášení a symboly','LCD · Messages and symbols','8888 se všemi symboly je test při startu. °C/°F značí jednotku. Run značí aktivní záznam, křížek alarm. Obnova řídí střídání teploty, minima a maxima. Restart nebo změna profilu vynuluje statistiku relace.<br><b>Lo / Hi / AvG / bAt</b> · minimum, maximum, průměr, napájení v mV. Baterie svítí pod 2,5 V do návratu na 2,6 V. Samotná baterie značí přerušený zápis.<br><b>PAUS</b> · pauza. <b>FULL</b> · plná paměť, uložte data. <b>UPd</b> · žádost o aktualizaci.<br><b>rtc (rtr)</b> · relativní čas, měření může pokračovat. Prázdný LCD · ověřte režim displeje a napájení.','All segments (8888) light at startup. °C/°F show units. Run means logging, a cross means alarm. Refresh controls rotation of temperature, minimum and maximum. Restart or profile change resets session statistics.<br><b>Lo / Hi / AvG / bAt</b> · minimum, maximum, mean, supply in mV. Battery warning below 2.5 V clears at 2.6 V. Battery alone means writes suspended.<br><b>PAUS</b> · paused. <b>FULL</b> · memory full, save data. <b>UPd</b> · update requested.<br><b>rtc (rtr)</b> · relative time, logging can continue. Blank LCD · check display mode and power.'],
 ['LCD · Chyby','LCD · Errors','9901 kalibrace ADC · 9902 start ADC · 9903 převod ADC · 9904 čidlo mimo rozsah · 9905 chyba paměti, uložte data · 9906 hodiny nedostupné, nastavte čas.','9901 ADC calibration · 9902 ADC startup · 9903 ADC conversion · 9904 sensor out of range · 9905 storage error, save data · 9906 clock unavailable, set time.'],
 ['Aktualizace','Firmware update','V nastavení vytvořte UPDATE.TXT, zkopírujte na USB, vysuňte a podržte tlačítko 2 s. Na disk TSUPDATE zkopírujte důvěryhodný FIRMWARE.BIN a vysuňte. Při přerušení připojte znovu a opakujte. Během aktualizace se neměří. CRC neověřuje autora.','Create UPDATE.TXT in Settings, copy to USB, eject and hold for 2 s. Copy trusted FIRMWARE.BIN to TSUPDATE and eject. Reconnect and retry if interrupted. Logging stops during updates. CRC does not authenticate the author.'],
 ['Data ze záznamníku','Recorder data','DATA.CSV obsahuje teploty v °C. Graf řadí vzorky za sebou i přes pauzy. Další CSV otevřete přímo z PC.','DATA.CSV stores °C. Samples appear consecutively even across pauses. Open other CSV files locally.'],
 ['Analýza a profily','Analysis and profiles','Porovnání zarovná řady podle pořadí. Průměr a MKT ve výřezu váží každý vzorek stejně. RANGE.CSV je pro tabulkový procesor. Pro nové načtení použijte DATA.CSV. Místní profily a poznámky zůstávají v prohlížeči. Obnovení předchozí konfigurace přes HID vyžaduje dvě platné různé verze. Po obnově disk znovu připojte.','Comparison aligns by sample index. Mean and MKT give each visible sample equal weight. RANGE.CSV is for spreadsheets. Reopen DATA.CSV for import. Local profiles and notes stay in the browser. HID restore requires two distinct valid profiles. Remount after restoring.'],
 ['Meze v grafu','Chart limits','Oranžová označuje interval po vzorku mimo aktuální meze. Odhad předpokládá stálou teplotu do dalšího vzorku a vynechává mezery delší než 1,5násobek nastaveného intervalu. Historie alarmů se řídí tehdejším nastavením včetně zpoždění. Tisk použije viditelný výřez a celou historii událostí.','Orange marks the interval following an out-of-range reading under current limits. This estimate holds readings until the next sample and excludes gaps over 1.5 times the selected interval. Recorded alarms follow the original settings including delay. Printing uses the visible range and all events.'],
 ['Graf teploty','Temperature graph','Kolečko nebo +/− mění měřítko. Tažení nebo ←/→ posouvá graf. Klávesa 0 zobrazí vše. Statistika platí pro výřez.','Scroll or use +/− to zoom. Drag or use ←/→ to pan. Press 0 to reset. Statistics cover the visible range.'],
 ["Žluté tlačítko", "Yellow button", "Rozestup pod 0,42 s. Volba na 7 s. Statistiky vyžadují vzorky.<br><br><b>1×</b> · Aktuální teplota<br><b>2×</b> · Minimum relace<br><b>3×</b> · Maximum relace<br><b>4×</b> · Průměr relace<br><b>5×</b> · Napájecí napětí v mV. Při připojení může pocházet z USB.<br><br>Krátký stisk také potvrdí odeznělý alarm. Po bezpečném vysunutí disku první krátký stisk obnoví USB soubory. Znovu otevřete START.HTM.<br><br>Podržení 2 s pozastaví nebo obnoví záznam, pokud to stav zařízení dovoluje. V režimu Teploměr se pauza nepoužívá.<br><br>Pozor! Po vysunutí s platným CLEAR.TXT nebo UPDATE.TXT potvrdí podržení 2 s během následujících 30 s smazání historie nebo aktualizaci. Pro zrušení krátce stiskněte. Při zapnutí s drženým tlačítkem se spustí aktualizátor TSUPDATE.", "Tap within 0.42 s. Selection lasts 7 s. Statistics require samples.<br><br><b>1×</b> · Current temperature<br><b>2×</b> · Minimum (session)<br><b>3×</b> · Maximum (session)<br><b>4×</b> · Average (session)<br><b>5×</b> · Supply voltage in mV. USB may supply power while connected.<br><br>A tap also acknowledges a cleared alarm. After safe eject, the first tap refreshes the USB files. Reopen START.HTM.<br><br>Hold for 2 s to pause or resume logging when available. Thermometer mode has no pause.<br><br>Caution! After ejecting with a valid CLEAR.TXT or UPDATE.TXT, holding for 2 s within 30 s confirms history erasure or update mode. Tap to cancel. Holding the button during power-up starts the TSUPDATE updater."],
 ["Smazání souborů z USB", "Deleting USB files", "Smazání kopií na USB zachová měření i profil. Vysuňte a klepnutím obnovte soubory. Disk neformátujte. Historii lze nevratně vymazat příkazem CLEAR.TXT a potvrzením tlačítkem.", "The USB drive shows a snapshot. Deleting files leaves readings and settings intact. Safely eject and tap to regenerate files. Do not format the drive. CLEAR.TXT followed by button confirmation permanently erases history."],
 ['Historie alarmů','Alarm history','Zapněte záznam událostí. Na přehledu otevřete EVENTS.CSV pro poslední alarmy a návraty do pásma. STATUS.TXT uvádí zvlášť MIN/MAX uložených dat a relace od restartu nebo změny nastavení.','Enable event logging. Open EVENTS.CSV on Overview for recent alarms and recoveries. STATUS.TXT separates recorded MIN/MAX from session extrema since restart or configuration change.'],
 ['Soubory na USB','USB files','START.HTM obsahuje aplikaci, návod a snímek dat i nastavení. Nahraďte CONFIG.TXT staženým souborem a bezpečně vysuňte.','START.HTM includes the app, guide, data and settings at mount. Replace CONFIG.TXT with the downloaded file and eject safely.'],
 ['Režimy měření','Operating modes',...([0,1].map(i=>Object.keys(modes).map(k=>'<b>'+labels[k][i]+'</b><br>'+modes[k][i]).join('<br><br>')))],
 ['Alarmy a paměť','Alarms and memory','Zpoždění určuje dobu mimo rozsah před alarmem. Hystereze určuje, jak daleko se teplota musí vrátit dovnitř rozsahu. Při zaplnění se záznam zastaví nebo přepíše nejstarší stránku vzorků.','Delay sets how long a limit must be exceeded. Hysteresis sets how far the temperature must return inside the limits. Full memory will stop recording or overwrite the oldest page of samples.'],
 ['Čas a jazyk','Time and language','TIME.TXT přeneste ihned. Seřízení funkčních hodin a opakované uložení stejného profilu zachovají pauzu. Místní čas určuje PC, UTC_OFFSET zůstává v profilu. Jazyk nemění klíče.','Copy TIME.TXT immediately. Clock adjustment and saving the same profile preserve pause. Local time uses the PC zone. UTC_OFFSET stays in the profile. Keys are language independent.'],
 ['Chyby a obnova','Errors and recovery','Neplatný import návrh nezmění. Opravte chybějící, neznámé nebo duplicitní klíče. Výchozí hodnoty mění jen návrh.','Invalid imports preserve the draft. Fix missing, unknown or duplicate keys. Defaults only reset the draft.'],
 ];
 guide.push(['Skrytá nastavení','Hidden settings','Skryté volby zůstanou v návrhu. CONFIG.TXT uloží všech 24 klíčů, pro skryté použije výchozí hodnoty nebo hodnoty režimu.','Hidden fields stay in the draft. CONFIG.TXT saves all 24 keys with default or mode values for hidden fields.']);
 $('guide').innerHTML='<h1>'+t('Návod k použití','User guide')+'</h1>'+guide.map((f,i)=>'<details '+(!i?'open':'')+'><summary>'+f[lang]+'</summary><p>'+f[lang+2]+'</p></details>').join('')+'<details><summary>'+t('Přehled všech parametrů','All settings')+'</summary>'+fields.map(f=>'<p><code>'+f[0]+'</code> · '+f[2+lang]+'<small>'+spec(f[4])+'</small></p>').join('')+'</details>';
 connectPanel();profiles();$('night').onclick=()=>document.documentElement.classList.toggle('dark');
 form();show(page);dashboard(files);refresh();
 if(recording){
  const info=document.createElement('h2');
  info.textContent=(deviceStatus?values.NAME:'DATA.CSV')+' · '+t('Nastavení grafu','Chart settings')+' · '+values.INTERVAL+' s';
  files.after(info);
 }
}
$('cs').onclick=()=>{lang=0;render()};$('en').onclick=()=>{lang=1;render()};
$('reset').onclick=()=>{values=defaults();put('notice','');form()};
$('save').onclick=()=>{if(!errors(effective(values)).length)download('CONFIG.TXT',config())};
$('clock').onclick=()=>download('TIME.TXT','UTC='+new Date().toISOString().slice(0,19)+'Z\r\n');
$('import').onclick=()=>$('file').click();
$('file').onchange=async e=>{
 let f=e.target.files[0];if(!f)return;
 try{
  if(f.size>8192)throw Error(t('Soubor překračuje 8 KiB.','File exceeds 8 KiB.'));
  values=parse(await f.text());form();put('notice',t('Nastavení načteno.','Settings loaded.'));
 }catch(err){put('notice',t('Import odmítnut. ','Import rejected. ')+err.message)}
 e.target.value='';
};
if(window.tsSnapshot){
 const [data,runs,stats,status]=window.tsSnapshot.split("~");runStarts=new Set(runs.trim().split(/\s+/).map(Number));diag=stats.trim().split(/\s+/).map(Number);deviceStatus=status||"";
 const [cfg,csv,events]=data.trim().split(/(?=unix_utc_s[;,\t])/);
 values=parse(cfg.trim());
 if(csv.trim().includes('\n'))recording=readData(csv.trim());
 notices=readEvents(events.trim());
}
render();