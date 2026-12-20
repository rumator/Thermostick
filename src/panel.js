let basic=false,step=0;
function setup(){
 const b=$('nextStep');
 if(!b)return;
 b.hidden=!step;
 if(step){
  put('intro',[null,t('1/3 · Pojmenujte zařízení a zvolte jednotku.','1/3 · Name the device and choose units.'),t('2/3 · Zvolte režim měření a interval.','2/3 · Choose mode and interval.'),t('3/3 · Zkontrolujte alarmy a uložte nastavení.','3/3 · Review alarms and save settings.')][step]);
  b.textContent=step===3?t('Kontrola','Review'):t('Další','Next')
 }
}
function hiddenField(k){
 if(!basic)return false;
 const groups=[['NAME','UNIT'],['MODE','INTERVAL','AUTO_START'],['ALARM','ALARM_LOW','ALARM_HIGH']];
 return !(step?groups[step-1]:groups.flat()).includes(k)
}
function disconnected(){
 clearInterval(timer);verified=hid=null;live=[];healthData=null;put('details','');
 put('reading','—');put('liveInfo','');$('trace').setAttribute('points','');
 $('signal').hidden=true;$('strip').hidden=false;put('hidMsg',t('Odpojeno','Disconnected'))
}
async function attach(dev){
 clearInterval(timer);
 if(hid?.opened&&hid!==dev)await hid.close();
 verified=null;hid=dev;live=[];rev=diag[12];$('plan').dataset.loaded='';
 try{
  if(!dev.opened)await dev.open();
  dev.oninputreport=e=>{if(dev===hid)reply?.(e.data)};
  await rpc(0,1);
  timer=setInterval(()=>{if(!reply&&!writing)rpc(0,1).catch(e=>{if(hid===dev){disconnected();put('hidMsg',e.message)}})},1000)
 }catch(e){disconnected();throw e}
 const {time,flags}=clockSample,utc=Math.floor(Date.now()/1000);
 if(diag.length===14 && !(flags&20) && utc>=1704067200 && utc<4102444800 && (flags&2 || Math.abs(utc-time)>5)){
  await rpc(3,utc);
  return t('Čas nastaven podle PC','Clock set from PC')
 }
}
async function detect(){
 if(diag.length===14&&navigator.hid?.getDevices&&!hid&&!writing){
  const devices=(await navigator.hid.getDevices()).filter(d=>d.vendorId===0xcafe&&d.productId===0x4075&&d.collections.some(c=>c.usagePage===0xff31));
  if(devices.length===1&&!hid)transaction(()=>attach(devices[0]))
 }
}
window.addEventListener('load',detect);
navigator.hid?.addEventListener?.('connect',detect);
navigator.hid?.addEventListener?.('disconnect',e=>{if(e.device===hid)disconnected()});
function detailsLine(el,state,mv,n,pages){
 el.replaceChildren();
 for(const item of [state,t('Napájení','Supply')+' '+(mv?(mv/1000).toFixed(2).replace('.',t(',','.'))+' V':'—'),n+t(' vzorků',' samples'),t('Paměť ','Memory ')+(pages*100/767).toFixed(1).replace('.',t(',','.'))+' %']){
  const span=document.createElement('span');span.textContent=item;el.append(span,' ')
 }
 let m=document.createElement('meter');m.max=767;m.value=pages;m.title=pages+'/767';m.setAttribute('aria-label',t('Paměť','Memory'));el.lastElementChild.append(m)
}
function displayLive(temp,mv,n,flags,pages,state){
 $('signal').hidden=false;
 const bad=flags&0xff00,alarm=flags>>>16;
 let s=bad?'ERR':temp.toFixed(1);
 detailsLine($('metrics'),'USB · '+(bad?t('Chyba čidla','Sensor error'):state)+(alarm?' · ALARM':'')+(flags&2?' · R':' · UTC'),mv,n,pages);
 const canvas=$('lcd'),c=canvas.getContext('2d');
 canvas.setAttribute('aria-label',s+' °C');
 c.fillStyle=bad||alarm||flags&20?'#ffbf95':'#c3efdb';c.fillRect(0,0,410,118);
 c.strokeStyle=c.fillStyle='#153735';c.lineWidth=8;c.lineCap='round';
 let x=16;
 for(let ch of s){
  if(ch==='.'){c.fillRect(x-6,95,10,10);x+=14;continue}
  let mask=({E:121,R:80,'-':64})[ch]??[63,6,91,79,102,109,125,7,127,111][ch];
  [[0,0,39,0],[44,6,44,37],[44,49,44,80],[0,86,39,86],[-5,49,-5,80],[-5,6,-5,37],[0,43,39,43]].forEach(([a,b,d,e],i)=>{
   if(mask>>i&1){c.beginPath();c.moveTo(x+a,16+b);c.lineTo(x+d,16+e);c.stroke()}
  });x+=68
 }
 c.font='bold 34px system-ui';c.fillText('°C',347,47)
}
const powerKeys=['NORMAL','ECO','PERFORMANCE'];
function powerState(mode){
 if(!mode)return;
 powerMode=mode;
 if(!$('power'))return;
 powerKeys.forEach(k=>$('p'+k).setAttribute('aria-pressed',k===mode));
 put('cadence',mode==='PERFORMANCE'?t('USB stále aktivní','USB always active'):t('Kontrola USB po ','USB check every ')+(mode==='ECO'?30:6)+' s')
}
function powerBar(){
 const name=t('Spotřeba','Power mode');
 $('signal').insertAdjacentHTML('afterend','<article class="row" id="power"><div><b>'+name+'</b><br><small id="cadence"></small></div><div id="choices" role="group" aria-label="'+name+'"></div><small role="status" id="powerMsg"></small></article>');
 for(const [i,path] of [[1,'M20 3C14 8 4 3 4 14a7 7 0 0 0 7 6C20 20 21 10 20 3ZM3 22l12-12'],[0,'M3 19a10 10 0 1 1 18 0ZM12 14l5-6M11 14a1 1 0 1 0 2 0 1 1 0 1 0-2 0'],[2,'M14 2 4 14h7l-1 8 10-13h-7Z']]){
  const k=powerKeys[i];
  btn($('choices'),'p'+k,'',async()=>{
   if(writing||powerMode===k)return;
   const demo=!deviceStatus&&!verified;
   put('powerMsg','…');
   await transaction(async()=>{
    if(!demo){
     if(!verified)await openDevice();
     rev=await rpc(13,rev,i,new Uint8Array(Uint32Array.of(diag[13]??healthData.id).buffer))
    }
    powerState(k);
    values.POWER_MODE=k;
    if($('POWER_MODE'))$('POWER_MODE').value=k;
    refresh();
    return demo?t('Náhled','Preview'):t('Uloženo','Saved')
   });
   put('powerMsg',$('hidMsg').textContent)
  }).innerHTML=icon(path)+k[0]+k.slice(1).toLowerCase()
 }
 powerState(powerMode)
}
function dashboard(files){
 $('wizard')?.remove();
 const home=$('home'),hero=home.querySelector('.hero');
 home.insertAdjacentHTML('afterbegin','<div id="strip" class="row"></div><article id="signal" class="row" hidden><canvas role="img" width="410" height="118" id="lcd"></canvas><b id="metrics"></b></article>');
 powerBar();
 if(deviceStatus){
  let err=deviceStatus.match(/(?:SENSOR|STORAGE) ERROR/g);
  detailsLine($('strip'),t('Snímek','Snapshot')+' · '+(err?err.join(' · '):deviceStatus.split(/\r?\n/)[3]),+deviceStatus.match(/VDD mV = (\d+)/)?.[1],recording?.times.length||0,diag[6]);
  if(err)$('strip').style.color='#cc5220'
 }
 btn(deviceStatus?$('strip'):$('banner').parentElement,'wizard',t('Rychlé nastavení','Quick setup'),()=>{basic=true;step=1;show(1);form();$('NAME').focus()});
 $('simple')?.remove();
 $('nextStep')?.remove();
 $('reset').before(btn($('service'),'simple','',()=>{step=0;basic=!basic;refresh()}));
 $('fields').after(btn($('service'),'nextStep','',()=>{
  step=(step+1)%4;refresh();
  if(!step){
   if($('save').disabled){basic=false;refresh()}
   $('error').scrollIntoView({block:'center'})
  }
 }));
 $('nextStep').className='primary';
 btn($('plan'),'rollback',t('Obnovit předchozí konfiguraci','Restore previous configuration'),()=>{
  if(confirm(t('Obnovit předchozí profil? Po obnovení disk znovu připojte a otevřete nový START.HTM.','Restore the previous profile? Remount and reopen START.HTM afterwards.')))transaction(async()=>{await rpc(7,rev);rev=-1;put('notice',t('Znovu otevřete START.HTM','Reopen START.HTM'))})
 });
 btn($('all').parentElement,'fullscreen',t('Celá obrazovka','Full screen')+' ⛶',()=>document.fullscreenElement?document.exitFullscreen():hero.requestFullscreen());
 if(!recording)return;
 if(deviceStatus.includes('SENSOR ERROR')){
  hero.querySelector('.temp').textContent='ERR';
  hero.querySelector('small').textContent=t('Chyba čidla','Sensor error')
 }
 let notes=document.createElement('div');notes.className='row';notes.id='notes';
 notes.innerHTML='<small>'+t('Jen v tomto prohlížeči','Only in this browser')+'</small><input maxlength="64"><input maxlength="200">';
 files.after(notes);
 const sel=$('sessions');
 let key;
 function loadNotes(){
  let i=Number(sel?.value.split(',')[0]||0);
  key=JSON.stringify(['ThermoStick',deviceStatus.split(/\r?\n/)[1]||'CSV',recording.tags[i],recording.times[i]]);
  [...notes.querySelectorAll('input')].forEach((el,j)=>{
   el.placeholder=j?t('Popis','Description'):t('Název záznamu','Recording name');
   el.value='';
   try{el.value=localStorage.getItem(key+j)||''}catch{}
   el.oninput=()=>{try{localStorage.setItem(key+j,el.value)}catch{notes.firstChild.textContent=t('Neuloženo','Unsaved')}}
  })
 }
 sel?.addEventListener('change',loadNotes);loadNotes()
}
