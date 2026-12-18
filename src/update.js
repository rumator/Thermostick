function crc(buf){
 let v=-1;
 for(let b of buf){v^=b;for(let i=8;i--;v=(v>>>1)^(v&1?0xedb88320:0)){}}
 return ~v>>>0;
}
async function packageFW(file){
 if(!file || !file.size || file.size>176*512 || file.size%512)throw Error('FIRMWARE.BIN');
 const raw=new Uint8Array(await file.arrayBuffer()),n=raw.length/512,data=new Uint8Array(n*384);
 const u=i=>new DataView(raw.buffer).getUint32(i,true),sum=u(12);
 const magic=u(0),loader=magic===0x33425354,base=loader?0x8003000:0x8006000;
 if(loader?n>31:magic!==0x33555354||n<104)throw Error('TSU3 / TSB3');
 for(let i=0;i<n;i++){
  const k=i*512,b=raw.slice(k+32,k+416);
  if(u(k)!==magic||u(k+4)!==0x073c0001||u(k+8)!==n||u(k+12)!==sum||
     u(k+16)!==i||u(k+20)!==crc(b)||u(k+24)!==384||u(k+28)!==crc(raw.slice(k,k+28))||
     raw.slice(k+416,k+512).some(Boolean))throw Error('TSU3 / CRC');
  data.set(b,i*384);
 }
 if(crc(data)!==sum||u(32)!==0x20004f00||!(u(36)&1)||u(36)<=base||u(36)>=base+Math.min(data.length,0x9a80))throw Error('CRC / ARM');
 return {data,n,sum,magic,loader};
}
async function transferFW({data,n,sum,magic,loader},status,expected){
 const [dev]=await navigator.hid.requestDevice({filters:[{vendorId:0xcafe,productId:loader?0x4077:0x4076,usagePage:0xff31}]});
 if(!dev)throw Error('TSUPDATE');
 let seq=0,tag;
 async function packet(op,x,chunk){
  const p=new Uint8Array(64),v=new DataView(p.buffer),set=(i,y)=>v.setUint32(i,y,true);
  p.set([84,83,op,++seq&255]);set(4,x);
  if(chunk){p.set(chunk,8);set(56,tag)}
  if(op===17){set(8,n);set(12,sum);set(16,0x073c0001);set(20,magic);set(24,0x30001)}
  set(60,crc(p.slice(0,60)));
  return new Promise((ok,bad)=>{
   let finished=false;const end=e=>{if(finished)return;finished=true;clearTimeout(timer);dev.oninputreport=null;e?bad(e):ok()};
   const timer=setTimeout(()=>end(Error('USB timeout')),5000);
   dev.oninputreport=({data:r})=>{
    if(r.byteLength!==64||r.getUint16(0)!==0x5453||r.getUint8(3)!==p[3])return;
    const u=i=>r.getUint32(i,true);
    if(crc(new Uint8Array(r.buffer,r.byteOffset,60))!==u(60))return end(Error('CRC'));
    const code=r.getUint8(2);
    if(code)return end(Error(['','CRC','USB ID','Version / board','Sequence','VDD '+u(20)+' mV','ARM vectors','FLASH '+u(28).toString(16),'Image CRC'][code]||'ThermoStick '+code));
    if(u(12)!==0x30001||u(16)!==magic||u(32)<0x301) return end(Error('Loader version / target'));
    if(tag!=null&&u(4)!==tag)return end(Error('USB ID'));
    if(op===18&&u(8)!==x+1)return end(Error('Sequence'));
    if(op===16)status.textContent='Boot '+(loader?'A':'B')+' '+(u(32)>>8)+'.'+(u(32)&255)+(u(24)?' · Boot loop':'');
    tag=u(4);end()
   };
   dev.sendReport(0,p).catch(end)
  })
 }
 async function send(op,x=0,chunk){
  for(let i=0;;i++){
   try{return await packet(op,x,chunk)}
   catch(e){if(i>=2||!['CRC','USB timeout','NetworkError'].includes(e.message)&&e.name!=='NetworkError')throw e}
  }
 }
 await dev.open();
 try{
  await send(16);
  if(expected!=null&&tag!==expected)throw Error('USB ID');
  await send(17,tag);
  for(let i=0;i<n*8;i++){
   await send(18,i,data.subarray(i*48,i*48+48));
   if(i%8===7)status.textContent=Math.floor((i+1)*100/(n*8))+' %'
  }
  await send(19,tag);
  status.textContent='OK · CRC · Restart'
 }finally{await dev.close().catch(()=>{})}
}
function recovery(){
 const b=document.querySelector('button'),p=document.querySelector('p:last-of-type'),input=document.querySelector('input');
 let pkg;
 b.disabled=true;
 input.onchange=async()=>{
  b.disabled=input.disabled=true;
  try{pkg=await packageFW(input.files[0]);if(pkg.loader!==document.title.includes(' A '))throw Error('Wrong file');p.textContent='CRC OK';b.disabled=false}
  catch(e){p.textContent=e.message}
  finally{input.disabled=false}
 };
 b.onclick=async()=>{
  b.disabled=input.disabled=true;
  try{await transferFW(pkg,p,parseInt(document.title.slice(-8),16))}
  catch(e){p.textContent=e.message;b.disabled=input.disabled=false}
 }
}
