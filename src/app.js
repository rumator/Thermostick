const $=id=>document.getElementById(id),put=(id,s)=>$(id).textContent=s;
function download(name,data){
 const a=document.createElement('a');a.href=URL.createObjectURL(new Blob([data],{type:'text/plain;charset=utf-8'}));a.download=name;a.click();setTimeout(()=>URL.revokeObjectURL(a.href),3000);
}
function refresh(){
 if($('simple'))put('simple',basic?t('Pokročilé','Advanced'):t('Zjednodušit','Simple'));
 if(basic)put('intro',t('1. Zadejte název. 2. Zvolte režim, interval a alarmy. 3. Zkontrolujte návrh a uložte nastavení.','1. Name the device. 2. Choose mode, interval and alarms. 3. Review draft and save settings.'));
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
try{document.documentElement.classList.toggle('dark',localStorage.tsTheme==='dark')}catch{}
function icon(path){
 return '<svg aria-hidden="true" width="18" height="18" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.9" stroke-linecap="round" stroke-linejoin="round"><path d="'+path+'"/></svg>'
}
function show(i){
 $('banner').hidden=!!i;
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
function csvLines(text){
 const lines=text.replace(/^\uFEFF/,'').trimEnd().split(/\r?\n/);
 const m=/([;,\t])utc_time_yyyy_mm_dd$/.exec(lines[0]);
 if(!m)return lines;
 return lines.map(line=>{
  // The snapshot removes trailing whitespace, including a final empty TSV field.
  if(m[1]==='\t' && line.startsWith('R') && line.split('\t').length===lines[0].split('\t').length-1)return line;
  const i=line.lastIndexOf(m[1]);
  if(i<0)throw Error();
  return line.slice(0,i)
 })
}
function readData(text){
 const lines=csvLines(text);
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
   const lines=csvLines(text);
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
 [t('Přehled','Overview'),t('Nastavení','Settings'),t('Návod','Guide'),t('Živě','Live')].forEach((n,i)=>{let b=document.createElement('button');b.innerHTML=icon(['M3 4v16h18M6 14l5-6 4 4 6-7','M3 7h3m5 0h10M3 17h10m5 0h3M6 7a2.5 2.5 0 1 0 5 0 2.5 2.5 0 1 0-5 0M13 17a2.5 2.5 0 1 0 5 0 2.5 2.5 0 1 0-5 0','M12 6Q7 3 2 5v14q5-2 10 1 5-3 10-1V5q-5-2-10 1v14','M2 12h5l3-9 4 18 3-9h5'][i])+n;b.onclick=()=>show(i);nav.append(b)});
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
 const sy=v=>hi===lo?67.5:110-85*(v-lo)/(hi-lo),y=i=>sy(samples[i]);
 const clamp=(n,lo,hi)=>Math.max(lo,Math.min(hi,n));
 function time(i,full=false){
  if(recording){
   const j=Math.round(i);
   return stampText(recording.times[j],recording.tags[j],full);
  }
  const m=360+i*15;
  return String(Math.floor(m/60)).padStart(2,'0')+':'+String(m%60).padStart(2,'0');
 }
 $('home').innerHTML='<div class="hero"><div><small>'+t('Ukázka měření','Sample reading')+'</small><div class="temp">'+temp(samples.at(-1))+'<span> °C</span></div><small>ThermoStick_01 · 12:00</small></div><div class="plot"><div id="chart" tabindex="0" role="slider" aria-label="'+t('Čas a teplota','Time and temperature')+'" aria-valuemin="0" aria-valuemax="'+(samples.length-1)+'"><output id="tip" hidden></output><svg viewBox="0 0 600 145"  width="100%" aria-hidden="true"><defs><linearGradient id="fill" x2="0" y2="1"><stop stop-color="#43e9c2" stop-opacity=".38"/><stop offset="1" stop-color="#43e9c2" stop-opacity="0"/></linearGradient></defs><path d="M0 25H590M0 67.5H590M0 110H590" stroke="#426071" stroke-dasharray="4 5"/><rect id="band" fill="#22a889" opacity=".23" width="590"/><path id="secondLine" fill="none" stroke="#77c8ff" stroke-width="2"/><path id="area" fill="url(#fill)"/><path id="line" fill="none" stroke="#58ebc6" stroke-width="3" stroke-linejoin="round"/><path id="outside" fill="none" stroke="#ff9475" stroke-width="4" stroke-linecap="round"/><circle id="edge" cx="590" r="6" fill="#ffd080"/><g id="marker" visibility="hidden"><path d="M0 10V115" stroke="#ffd080" stroke-dasharray="4 3" stroke-width="2"/><circle id="point" r="7" stroke="#103c3b" stroke-width="3" fill="#ffd080"/></g><g fill="#bdd2e2" font-size="16"><g text-anchor="end" dominant-baseline="middle" class="axis">'+(hi===lo?[.5]:hi-lo<2?[0,1]:[0,.5,1]).map(f=>'<text x="-7" y="'+(25+85*f)+'">'+temp(hi-f*(hi-lo))+'</text>').join('')+'</g><text id="firstTime"  y="142"></text><text id="midTime" x="295" text-anchor="middle" y="142"></text><text id="lastTime" x="590" text-anchor="end" y="142"></text></g></svg></div><div class="tools"><button id="earlier">←</button><button id="later">→</button><button id="out">−</button><b id="scale"></b><button id="in">+</button><button id="all">'+t('Celý záznam','Full range')+'</button></div><small>'+t('Kolečkem měníte měřítko, tažením posouváte čas.','Scroll to zoom and drag to move through time.')+'</small></div></div><div id="period" aria-live="polite"></div><div id="limits"></div><div class="cards">'+['Minimum',t('Průměr','Average'),'Maximum'].map((k,i)=>'<article>'+icon(['M12 3v18m-7-7 7 7 7-7','M2 13h5l3-8 4 14 3-6h5','M12 21V3m-7 7 7-7 7 7'][i])+'<small>'+k+'</small><strong id="stat'+i+'"></strong></article>').join('')+'</div><article><h2>'+t('Jak začít','Getting started')+'</h2><p>'+t('Vyberte režim měření a upravte limity. Nastavení si můžete uložit do souboru a příště ho načíst zpět.','Choose a recording mode and adjust limits. Save your settings to a file and load it again later.')+'</p><div class="row"><button id="go" class="primary">'+t('Nastavit měření','Configure recording')+'</button><button id="help">'+t('Otevřít návod','Read guide')+'</button></div></article>';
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
 $('night').title=t('Změnit motiv','Change theme');
 for(const [id,cs,en] of [['earlier','Dříve','Earlier'],['later','Později','Later'],['in','Přiblížit','Zoom in'],['out','Oddálit','Zoom out']]){
  $(id).title=t(cs,en);$(id).setAttribute('aria-label',t(cs,en))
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
 put('previewLabel',t('Náhled profilu','Profile preview'));
 put('settings',t('Nastavení měření','Recording settings'));
 put('reset',t('Výchozí hodnoty','Reset draft'));
 put('how',t('Připojte ThermoStick přes USB.','Connect ThermoStick via USB.'));
 put('save',t('Uložit do zařízení','Save to device'));put('clock',t('Nastavit čas','Set time'));
 put('utc','UTC · PC');
 put('offline',t('Funguje bez internetu','Works offline'));put('notice','');
 const svc=$('service');
 svc.innerHTML='<h2>'+t('Údržba přes USB','USB maintenance')+'</h2>';
 function action(parent,id,name,fn){const b=document.createElement('button');b.id=id;b.textContent=name;b.onclick=fn;parent.append(b)}
 action(svc,'calibrate',t('Spočítat korekci','Calculate correction'),()=>{
  const number=label=>{const s=prompt(label)?.trim().replace(',','.');return s?Number(s):NaN};
  const a=number(t('Zobrazená teplota v °C','Displayed reading in °C'));if(!Number.isFinite(a))return;
  const b=number(t('Referenční teplota v °C','Reference reading in °C'));
  const v=Number(values.OFFSET)+b-a;
  if(!Number.isFinite(v)||Math.abs(v)>10)return alert(t('Neplatná korekce','Invalid correction'));
  values.OFFSET=v.toFixed(1);form();$('OFFSET').focus();
 });
 action(svc,'label',t('Přejmenovat disk','Rename drive'),()=>{
  const name=prompt(t('Název disku, 1–11 znaků','Drive label, 1–11 characters'))?.trim().toUpperCase();
  if(name && /^[A-Z0-9_-]{1,11}$/.test(name)&&name!=='TSUPDATE')transaction(async()=>{await rpc(8,diag[13],name.length,new TextEncoder().encode(name));return t('Uloženo. Obnovte disk.','Saved. Remount drive.')});
  else if(name)alert('A–Z, 0–9, _, - · 1–11');
 });
 action(svc,'erase',t('Smazat historii','Clear history'),()=>{
  if(diag.length!==14)return alert('USB / START.HTM');
  if(confirm(t('Nenávratně smazat všechna měření a události? Uložte si CSV.','Permanently clear readings and events? Save CSV first.')))transaction(async()=>{await rpc(9,diag[13],0x32555354);return 'Restart'})
 });
 const fwInput=document.createElement('input'),status=document.createElement('p');
 fwInput.type='file';fwInput.setAttribute('aria-label','FIRMWARE.BIN / LOADER.BIN');fwInput.accept='.bin';fwInput.id='firmware';status.role='status';
 svc.append(document.createElement('hr'),t('Aktualizace firmwaru','Firmware update')+' · '+(deviceStatus.match(/Boot A\/B [^\r\n]+/)?.[0]||'USB'),fwInput);
 svc.querySelector('h2').after(btn(svc,'linkUSB',t('Připojit ThermoStick','Connect ThermoStick'),()=>$('connect').click()));
 let pkg;
 const start=btn(svc,'update',t('Aktualizovat','Update'),()=>transaction(async()=>{
  if(diag.length!==14)throw Error('USB / START.HTM');
  if(!pkg||!confirm(pkg.loader?t('Aktualizovat zavaděč B? Neodpojujte USB.','Update loader B? Keep USB connected.'):t('Nainstalovat vybraný firmware? USB neodpojujte.','Install selected firmware? Keep USB connected.')))return;
  await rpc(pkg.loader?12:10,diag[13],0x32555354);
  fwInput.disabled=start.disabled=$('cs').disabled=$('en').disabled=true;go.hidden=false;
  status.textContent=t('Počkejte na TSUPDATE a povolte přenos.','Wait for TSUPDATE and allow transfer.');
 }));
 const go=btn(svc,'transfer',t('Povolit přenos','Allow transfer'),async()=>{
  go.disabled=true;
  try{await transferFW(pkg,status,diag[13]);go.hidden=true}
  catch(e){status.textContent=e.message+' · TSUPDATE / START.HTM'}
  finally{go.disabled=false}
 });
 svc.append(status);go.hidden=true;start.disabled=true;
 fwInput.onchange=async()=>{
  start.disabled=fwInput.disabled=true;pkg=null;
  try{pkg=await packageFW(fwInput.files[0]);status.textContent=(pkg.loader?'LOADER B':'APP')+' · CRC OK · '+pkg.sum.toString(16);start.disabled=false}
  catch(e){status.textContent=e.message}
  finally{fwInput.disabled=false}
 };



 if(recording)action(files,'report',t('Tisk / Uložit PDF','Print / Save PDF'),()=>window.print());
 if(window.tsSnapshot&&!recording){
  for(const el of document.querySelectorAll('.hero,.cards,#period'))el.hidden=true;
  put('banner',t('Zatím žádná měření.','No readings yet.'));
 }
 guidePage();
 connectPanel();profiles();$('night').onclick=()=>{
 const dark=document.documentElement.classList.toggle('dark');
 try{localStorage.tsTheme=dark?'dark':'light'}catch{}
 };
 form();show(page);dashboard(files);refresh();
 if(recording){
  const info=document.createElement('h2');
  info.textContent=(deviceStatus?values.NAME:'DATA.CSV')+' · '+t('Nastavení grafu','Chart settings')+' · '+values.INTERVAL+' s';
  files.after(info);
 }
}
$('cs').onclick=()=>{lang=0;render()};$('en').onclick=()=>{lang=1;render()};
$('reset').onclick=()=>{values=defaults();put('notice','');form()};
$('save').onclick=()=>$('applyNow').click();
$('clock').onclick=()=>transaction(async()=>{await rpc(3,Math.floor(Date.now()/1000));return t('Čas nastaven','Time set')});
if(window.tsSnapshot){
 const [data,runs,stats,status]=window.tsSnapshot.split("~");runStarts=new Set(runs.trim().split(/\s+/).map(Number));diag=stats.trim().split(/\s+/).map(Number);deviceStatus=status||"";
 const [cfg,csv,events]=data.trim().split(/(?=unix_utc_s[;,\t])/);
 values=parse(cfg.trim());
 if(csv.trim().includes('\n'))recording=readData(csv.trim());
 notices=readEvents(events.trim());
}
let powerMode=values.POWER_MODE;
render();
