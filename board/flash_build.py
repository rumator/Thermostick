from pathlib import Path
import subprocess,shutil,struct,os,sys,hashlib
root=Path(__file__).resolve().parents[1]
os.chdir(root)
gcc=Path(shutil.which("arm-none-eabi-gcc") or next(Path("C:/ST").glob("STM32CubeIDE*/STM32CubeIDE/plugins/*gnu-tools*/tools/bin/arm-none-eabi-gcc.exe")))
def tool(n):return gcc.with_name("arm-none-eabi-"+n+gcc.suffix)
elf=Path('artifacts/thermostick-240.elf')
elf.parent.mkdir(exist_ok=True)
subprocess.run([sys.executable,'board/ntc.py'],check=True)
sources=['firmware/'+f+'.c' for f in 'log store config disk recorder inbox display msc'.split()]
import gzip,base64,zlib
page=Path('USB/START.HTM').read_bytes()
payload='@@DATA@@'
Path('board/packed.htm').write_bytes(("""<!doctype html><meta charset=utf-8><title>ThermoStick</title><body>ThermoStick · Otevírám / Loading...<script>
async function openUI(){
 try{
 const stream=new Blob([Uint8Array.from(atob('"""+payload+"""'),c=>c.charCodeAt(0))]).stream().pipeThrough(new DecompressionStream('gzip'));
 const html=await new Response(stream).text();
 document.open();document.write(html);document.close();
 }catch(e){document.body.textContent='Použijte aktuální prohlížeč / Please use a recent browser.'}
}
window.tsSnapshot=String.raw"""+chr(96)).encode())
prefix,tail=Path('board/packed.htm').read_bytes().split(b'@@DATA@@')
import zopfli.gzip
head,js=page.split(b'<script>',1)
js,end=js.rsplit(b'</script>',1)
minified=subprocess.check_output(['node','-e',"""require('terser').minify(require('fs').readFileSync(0,'utf8'),{toplevel:true,compress:{passes:2}}).then(r=>process.stdout.write(r.code))"""],input=js)
page=head+b'<script>'+minified+b'</script>'+end
gz=zopfli.gzip.compress(page,numiterations=30)
Path('board/packed.htm').write_bytes(prefix+base64.b64encode(gz)+tail)
Path('board/web.bin').write_bytes(struct.pack('<HH',len(prefix),len(gz))+prefix+gz+tail)
recovery=Path('src/recovery.html').read_bytes()
code=subprocess.check_output(['node','-e',"require('terser').minify(require('fs').readFileSync(0,'utf8'),{toplevel:true}).then(r=>process.stdout.write(r.code))"],input=Path('src/update.js').read_bytes()+b'\nrecovery()')
for name,stage,package in [('recovery','B','FIRMWARE.BIN'),('rescue','A','LOADER.BIN')]:
 html=recovery.replace(b'@@JS@@',code).replace(b'ThermoStick 00000000',f'ThermoStick {stage} 00000000'.encode()).replace(b'ThermoStick USB',f'ThermoStick {stage} 3.2'.encode()).replace(b'FIRMWARE.BIN',package.encode())
 Path(f'board/{name}.inc').write_text('#define TAG_OFFSET '+str(html.index(b'00000000'))+'\n'+','.join(map(str,html)))
 Path(f'artifacts/{name}.htm').write_bytes(html)
for boot in ['rescue','updater',None]:
 out=elf.with_name(boot+".elf") if boot else elf
 args=[gcc,'-Os','-mcpu=cortex-m0plus','-mthumb','-ffreestanding','-Wall','-Wextra','-Werror','-ffunction-sections','-fdata-sections','-Wl,--gc-sections','-DTS_FLASH','-nostdlib','-Ifirmware','-Tboard/flash.ld','board/usb.c','board/sensor.c','board/web.S',*sources,'-lc_nano','-lgcc','-o',out]
 if boot:
  args[args.index('-DTS_FLASH')]='-DTS_BOOT'
  args[args.index('-Tboard/flash.ld')]='-Tboard/boot.ld'
  if boot=='rescue':
   args[args.index('-Tboard/boot.ld')]='-Tboard/rescue.ld'
   args.insert(1,'-DTS_RESCUE')
  args=args[:args.index('board/sensor.c')]+['firmware/display.c','firmware/msc.c','firmware/store.c','-lc_nano','-lgcc','-o',out]
 else:
  args[1:2]=['-Oz','-flto','-fno-ipa-cp','-fno-tree-dominator-opts','-fno-inline-functions-called-once','-Wl,-u,usb_main,-u,ts_write,-u,ts_eject,-u,ts_read']
 subprocess.run(args,check=True)
 subprocess.run([tool('size'),out],check=True)
 raw=out.with_suffix('.raw')
 subprocess.run([tool('objcopy'),'-O','binary',out,raw],check=True)
 data=raw.read_bytes()
 base={'rescue':0x08000000,'updater':0x08003000,None:0x08006000}[boot]
 sp,*vectors=struct.unpack_from('<48I',data)
 assert sp==0x20004f00 and all(base<v<base+min(len(data),0x9a80) and v&1 for v in vectors)
 if boot=='rescue':rescue=data.ljust(0x3000,bytes(1))
 elif boot:loader=data
assert Path('board/web.bin').read_bytes() in data
assert not any(data[0x9a80:0x9e00])
def package(name,magic,raw,limit):
 raw+=bytes(-len(raw)%384)
 n=len(raw)//384
 assert 0<n<=limit
 crc=zlib.crc32(raw)
 with Path('artifacts/'+name+'.BIN').open('wb') as f:
  for i in range(n):
   part=raw[384*i:384*i+384]
   h=struct.pack('<7I',magic,0x073c0001,n,crc,i,zlib.crc32(part),384)
   f.write(h+struct.pack('<I',zlib.crc32(h))+part+bytes(96))
 return raw,struct.pack('<III',magic,n,crc)+bytes(116)
b,mb=package('LOADER',0x33425354,loader,31)
app,ma=package('FIRMWARE',0x33555354,data[:0x9a80]+data[0x9e00:],176)
image=rescue+b.ljust(0x2f80,bytes(1))+mb+app[:0x9a80]+ma+bytes(0x300)+app[0x9a80:]
image=image.ljust(0x16c00,bytes(1))
assert len(image)==0x16c00
elf.with_suffix('.bin').write_bytes(image)
print(len(image),hashlib.sha256(image).hexdigest())
