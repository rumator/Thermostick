let verified,clockSample,healthData;
let runStarts=new Set(),hid,reply,timer,nonce=0,writing=false,live=[],diag=[],localTime=false,compare,rev;
function btn(parent,id,name,fn){
 let b=document.createElement('button');b.textContent=name;b.id=id;b.onclick=fn;parent.append(b);return b
}
async function rpc(op,x=0,y=0,extra=[]){
 if(reply||!hid?.opened||(op&&verified!==hid))throw Error(t('Připojte ThermoStick','Connect ThermoStick'));
 const p=new Uint8Array(64),v=new DataView(p.buffer);
 p.set([84,83,op,nonce=nonce%255+1]);v.setUint32(4,x,true);v.setUint32(8,op?y:1,true);p.set(extra,12);
 const r=await new Promise((ok,bad)=>{
  const done=(err,d)=>{clearTimeout(timeout);reply=null;err?bad(err):ok(d)};
  const timeout=setTimeout(()=>done(Error(t('Bez odpovědi','Timeout'))),3500);
  reply=d=>{if(d.byteLength===64&&d.getUint16(0)===0x5453&&d.getUint8(3)===p[3])done(null,d)};
  hid.sendReport(0,p).catch(e=>done(e));
 });
 if(r.getUint8(2))throw Error(t('Odmítnuto, kód ','Rejected, code ')+r.getUint8(2));
 const data=Array.from({length:15},(_,i)=>r.getUint32(4+i*4,true));
 const [time,,mv,n,flags,g,start,end,raw,up,writes,erases,shocks,pages]=data;
 if(!op){
  if(diag.length && data[14]!==diag[13])throw Error(t('Jiné zařízení. Otevřete jeho START.HTM.','Device mismatch. Open its START.HTM.'));
  verified=hid;clockSample={time,flags}
 }
 const opt=raw&255;
 if((!op||op===13)&&raw>>8)powerState(powerKeys[(raw>>8)-1]);
 if(rev==null)rev=g;
 let temp=r.getInt32(8,true)/10;
 if(!(flags&0xff00)&&time&&live.at(-1)?.time!==time){live.push({temp,time});if(live.length>300)live.shift()}
 const state=flags&16?t('Chyba paměti','Storage error'):flags&4?t('Nízké napětí','Low voltage'):flags&8?t('Mimo plán','Outside schedule'):flags&1?'PAUSE':flags&32?'STOP':flags&64?'MONITOR':flags&128?'LIVE':'RUN';
 displayLive(temp,mv,n,flags,pages,state);
 put('reading',(flags&0xff00?'ERR':temp.toFixed(1)+' °C')+' · '+state+' · '+mv+' mV');
 put('liveInfo',n+t(' vzorků',' samples')+' · '+up+' s · '+pages+'/767 · FLASH '+writes+' / '+erases+' · Δ ≥ 1 °C × '+shocks);
 healthData={id:data[14],utc:flags&2||!time?null:time,mv,samples:n,flags,generation:g,plan_start:start,plan_end:end,options:opt,uptime:up,writes,erases,shocks,pages,temp_C:flags&0xff00?null:temp,sensor:flags>>8&255,alarm:flags>>16};
 put('details','ID '+(diag[13]??data[14])+' · '+(100*pages/767).toFixed(1)+' % · RTC '+(healthData.utc?new Date(time*1000).toISOString():'REL')+' · ADC '+(flags>>8&255)+' · Alarm '+(flags>>16));
 const a=live.map(q=>q.temp),lo=Math.min(...a),hi=Math.max(...a);
 $('trace').setAttribute('points',a.map((z,i)=>[i*580/Math.max(1,a.length-1),78-67*(z-lo)/Math.max(.1,hi-lo)]).join(' '));
 if(!op&&$('plan').dataset.loaded!=='1'){
  $('plan').dataset.loaded='1';
  $('dst').checked=!!(opt&4);$('compress').checked=!!(opt&1);$('adaptive').checked=!!(opt&2);
  for(const [id,val] of [['begin',start],['finish',end]])$(id).value=val?new Date(val*1000).toISOString().slice(0,16):'';
 }
 return g;
}
async function transaction(fn){
 if(writing)return;
 writing=true;
 try{
  while(reply)await new Promise(r=>setTimeout(r,30));
  let result=await fn();put('hidMsg',typeof result==='string'?result:t('Hotovo','Done'));if(page===1)put('notice',typeof result==='string'?result:t('Hotovo','Done'));
 }catch(e){put('hidMsg',e.message);if(page===1)put('notice',e.message)}
 finally{writing=false}
}
async function openDevice(){
  if(!navigator.hid)throw Error('ThermoStick · Chrome / Edge');
  const [dev]=await navigator.hid.requestDevice({filters:[{vendorId:0xcafe,productId:0x4075,usagePage:0xff31}]});
  if(!dev)throw Error('—');
  return attach(dev);
}
function connectPanel(){
 const panel=$('online');
 panel.innerHTML='<article><h2>'+t('Živé měření','Live readings')+'</h2><p>'+t('V Chrome nebo Edge vyberte ThermoStick. Graf uchová posledních 300 bodů po dobu otevření stránky. Data na disku se obnoví až při novém připojení.','Choose ThermoStick in Chrome or Edge. The chart keeps the last 300 points while the page is open. Drive files refresh on remount.')+'</p><div class="row" id="controls"></div><p role="status" id="hidMsg"></p><strong id="reading">—</strong><svg viewBox="0 0 580 90" width="100%"><polyline id="trace" fill="none" stroke="#58ebc6" stroke-width="2"/></svg><small id="liveInfo"></small></article><article id="plan"><h2>'+t('Plán a paměť','Schedule and storage')+'</h2><label>Start UTC <input type="datetime-local" id="begin"></label><label>Stop UTC <input type="datetime-local" id="finish"></label><label><input id="adaptive" type="checkbox">'+t('Zrychlit na 2 min při změně ≥ 1 °C','Sample faster for 2 min after a ≥ 1 °C change')+'</label><label><input id="compress" type="checkbox">'+t('Komprese v režimu záznamníku','Logger compression')+'</label><p>'+t('Při výpadku mohou chybět poslední 4 hodnoty. Prázdné časy vypnou plán. Plán vyžaduje UTC.','Power loss may discard the last 4 values. Empty times disable scheduling. Schedules require UTC.')+'</p></article><article id="health"></article>';
 $('plan').insertAdjacentHTML('beforeend','<label><input id="dst" type="checkbox">Windows RTC + LCD · CET/CEST (Praha)</label>');
 const controls=$('controls');
 btn(controls,'connect',t('Připojit','Connect'),()=>transaction(openDevice)).className='primary';
 for(let [op,label] of [[1,'Start'],[2,t('Pauza','Pause')],[3,t('Nastavit čas','Set time')]])btn(controls,'op'+op,label,()=>transaction(()=>rpc(op,Math.floor(Date.now()/1000))));
 btn($('plan'),'savePlan',t('Uložit plán do ThermoSticku','Save schedule to ThermoStick'),()=>transaction(()=>{
  let date=id=>$(id).value?Date.parse($(id).value+'Z')/1000:0;
  let a=date('begin'),b=date('finish');
  if([a,b].some(x=>x&&!(x>=978307200&&x<4102444800))||b&&a>=b)throw Error('UTC');
  return rpc(4,a,b,[+$('compress').checked+2*$('adaptive').checked+4*$('dst').checked]);
 }));
 btn($('service'),'applyNow',t('Použít nastavení v ThermoSticku','Apply settings to ThermoStick'),()=>transaction(async()=>{
  const e=errors(effective(values));if(e.length)throw Error(e[0]);
  const buf=new TextEncoder().encode(config().split(/\r?\n/).filter(x=>x&&!x.startsWith('#')).join('\n')+'\n');
  if(buf.length>512)throw Error('512 B');
  for(let i=0;i<buf.length;i+=52){const part=buf.slice(i,i+52);await rpc(5,i,part.length,part)}
  rev=await rpc(6,buf.length,crc(buf),new Uint8Array(Uint32Array.of(rev).buffer));powerState(values.POWER_MODE);
 })).className='primary';
 const health=$('health');
 health.innerHTML='<h2>'+t('Diagnostika','Diagnostics')+'</h2>';
 health.insertAdjacentHTML('beforeend','<p id="details"></p>');
 if(diag.length){
  btn(health,'reportUSB',t('Stáhnout diagnostiku','Download diagnostics'),()=>download('DEVICE.JSON',JSON.stringify({id:diag[13],mount:deviceStatus,boots,reset_flags:flags,live:healthData??null},null,2)));
  btn(health,'restart',t('Restartovat','Restart'),()=>{if(confirm(t('Restartovat zařízení?','Restart device?')))transaction(()=>rpc(11,diag[13],0x32555354))});
  const [flags,boots,up,w,e,s,pages,seq,opt,start,end,total]=diag;
  const cause=flags&32?'IWDG':flags&16?'SW':flags&8?'POWER':flags&4?'PIN':'0x'+flags.toString(16);
  const rows=[[t('Starty / poslední reset','Boots / last reset'),boots+' / '+cause],[t('Běh / od ztráty napájení','Uptime / since power loss'),up+' / '+total+' s'],[t('Zápisy slov / mazání stránek','Word writes / page erases'),w+' / '+e],[t('Stránky / odhad oběhů','Pages / estimated ring passes'),pages+'/767 · '+(seq/768).toFixed(2)],[t('Do zaplnění při pravidelném měření','To capacity at steady cadence'),'≈ '+((767-pages)*(opt&1?126:26)*values.INTERVAL/86400).toFixed(2)+' d'],['Δ ≥ 1 °C',s]];
  health.insertAdjacentHTML('beforeend','<h3>'+t('Při připojení','At mount')+'</h3>');
  for(const row of rows){let p=document.createElement('p');p.textContent=row.join(' · ');health.append(p)}
 }
 health.insertAdjacentHTML('beforeend','<h3>'+t('Výdrž podle naměřeného proudu','Runtime from measured current')+'</h3><div class="row"><input type="number" placeholder="mAh" id="mah"><input type="number" placeholder="µA" id="ua"><output id="life"></output></div>');
 $('mah').oninput=$('ua').oninput=()=>put('life',$('mah').value>0&&$('ua').value>0?'≈ '+Math.floor(1000*$('mah').value/24/$('ua').value)+' d':'—');
}

function analytics(files){
 let panel=document.createElement('article');
 panel.id='analysis';$('home').querySelector('.cards').after(panel);
 panel.innerHTML='<details><summary>'+t('Analýza výřezu','Range analysis')+'</summary><p id="mkt"></p><h3>Histogram · °C</h3><div id="hist"></div><h3>'+t('Denní souhrn · minimum / průměr / maximum','Daily summary · min / mean / max')+'</h3><div id="heat" class="row"></div></details>';
 btn(files,'local',localTime?'UTC':t('Místní čas','Local time'),()=>{localTime=!localTime;render()});
 btn(files,'rangeCsv',t('Výřez CSV','Range CSV'),()=>{
  const {times,tags,samples}=recording;
  let rows=['time;temperature_C'];
  for(let i=windowStart;i<=+panel.dataset.end;i++)rows.push(stampText(times[i],tags[i],true)+';'+(samples[i]/10).toFixed(1));
  download('RANGE.CSV',rows.join('\r\n'));
 });
 let picker=document.createElement('input');picker.type='file';picker.hidden=true;picker.accept='.csv';picker.id='second';
 files.append(picker);
 btn(files,'compare',compare?t('Zrušit porovnání','Remove comparison'):t('Porovnat CSV','Compare CSV'),()=>{if(compare){compare=null;render()}else picker.click()});
 picker.onchange=async()=>{try{compare=readData(await picker.files[0].text());render()}catch{put('dataError','CSV')}};
 if(compare)files.append(t('Modře druhá řada podle pořadí vzorků','Blue series aligned by sample index'));
}
function analyse(part,start,end,temp){
 const panel=$('analysis');panel.dataset.end=end;
 panel.querySelector('summary').onclick=()=>setTimeout(()=>analyse(part,start,end,temp),0);
 if(!panel.firstChild.open)return;
 let days=new Map(),bins=new Map(),sum=0;
 for(let j=0;j<part.length;j++){
  const i=start+j,x=part[j]/10,k=Math.floor(x);
  sum+=Math.exp(-10000/(x+273.15));
  bins.set(k,(bins.get(k)||0)+1);
  let date=stampText(recording.times[i],recording.tags[i],true).split(' ')[0];
  const d=days.get(date)||[Infinity,0,-Infinity,0];
  d[0]=Math.min(d[0],x);d[1]+=x;d[2]=Math.max(d[2],x);d[3]++;
  days.set(date,d);
 }
 put('mkt','MKT ≈ '+(-10000/Math.log(sum/part.length)-273.15).toFixed(2)+' °C · '+t('stejná váha vzorků','equal sample weights')+' · ΔH/R = 10 000 K');
 $('hist').replaceChildren();$('heat').replaceChildren();
 for(const [k,n] of [...bins].sort((a,b)=>a[0]-b[0])){
  let bar=document.createElement('div');bar.style.borderLeft=120*n/part.length+'px solid #22a889';bar.textContent=' '+k+' … '+(k+1)+' °C · '+n;$('hist').append(bar)
 }
 for(const [key,[a,b,c,n]] of days){
  let cell=document.createElement('div');cell.className='cell';cell.style.background='hsl('+Math.max(0,Math.min(230,185-b/n*5))+' 68% 84%)';
  cell.textContent=key+' · '+[a,b/n,c].map(x=>x.toFixed(1)).join(' / ');$('heat').append(cell)
 }
}
function profiles(){
 const svc=$('service');
 try{
  let saved=JSON.parse(localStorage.getItem('tsProfiles')||'{}');
  let select=document.createElement('select');select.id='profiles';svc.append(select);
  const fill=()=>select.replaceChildren(...Object.keys(saved).map(x=>new Option(x,x)));
  fill();
  btn(svc,'keep',t('Uložit profil v PC','Save local profile'),()=>{
   const k=prompt(t('Název profilu','Profile name'))?.trim();if(!k||k==='__proto__'||errors(effective(values)).length)return;
   saved[k]=config();localStorage.setItem('tsProfiles',JSON.stringify(saved));fill();select.value=k;
  });
  btn(svc,'restore',t('Použít profil','Load profile'),()=>{if(select.value){values=parse(saved[select.value]);form()}});
 }catch{}
}
