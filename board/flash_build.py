from pathlib import Path
import subprocess,shutil,struct,os,sys,hashlib
root=Path(__file__).resolve().parents[1]
os.chdir(root)
gcc=Path(shutil.which("arm-none-eabi-gcc") or next(Path("C:/ST").glob("STM32CubeIDE*/STM32CubeIDE/plugins/*gnu-tools*/tools/bin/arm-none-eabi-gcc.exe")))
def tool(n):return gcc.with_name("arm-none-eabi-"+n+gcc.suffix)
elf=Path('artifacts/thermostick-222.elf')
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
gz=zopfli.gzip.compress(page,numiterations=10)
Path('board/packed.htm').write_bytes(prefix+base64.b64encode(gz)+tail)
Path('board/web.bin').write_bytes(struct.pack('<HH',len(prefix),len(gz))+prefix+gz+tail)
for boot in [True,False]:
 out=elf.with_name("updater.elf") if boot else elf
 args=[gcc,'-Os','-mcpu=cortex-m0plus','-mthumb','-ffreestanding','-Wall','-Wextra','-Werror','-ffunction-sections','-fdata-sections','-Wl,--gc-sections','-DTS_FLASH','-nostdlib','-Ifirmware','-Tboard/flash.ld','board/usb.c','board/sensor.c','board/web.S',*sources,'-lc_nano','-lgcc','-o',out]
 if boot:
  args[args.index('-DTS_FLASH')]='-DTS_BOOT'
  args[args.index('-Tboard/flash.ld')]='-Tboard/boot.ld'
  args=args[:args.index('board/sensor.c')]+['firmware/msc.c','firmware/store.c','-lc_nano','-lgcc','-o',out]
 else:
  args[1:2]=['-Oz','-flto','-fno-ipa-cp','-fno-tree-dominator-opts','-fno-inline-functions-called-once','-Wl,-u,usb_main,-u,ts_write,-u,ts_eject,-u,ts_read']
 subprocess.run(args,check=True)
 subprocess.run([tool('size'),out],check=True)
 raw=out.with_suffix('.raw')
 subprocess.run([tool('objcopy'),'-O','binary',out,raw],check=True)
 data=raw.read_bytes()
 base=0x08000000 if boot else 0x08002800
 sp,*vectors=struct.unpack_from('<48I',data)
 assert sp==0x20004f00 and all(base<v<base+len(data) and v&1 for v in vectors)
 if boot:
  assert len(data)<=10240
  loader=data.ljust(10240,bytes(1))
assert Path('board/web.bin').read_bytes() in data
data+=bytes(-len(data)%384)
n=len(data)//384
assert n<=140
magic=0x31555354
crc=zlib.crc32(data)
with Path('artifacts/FIRMWARE.BIN').open('wb') as f:
 for i in range(n):
  part=data[384*i:384*i+384]
  h=struct.pack('<7I',magic,0x073c0001,n,crc,i,zlib.crc32(part),384)
  f.write(h+struct.pack('<I',zlib.crc32(h))+part+bytes(96))
b=(loader+data).ljust(0xfa80,bytes(1))+struct.pack('<III',magic,n,crc)+bytes(116)
elf.with_suffix('.bin').write_bytes(b)
print(len(b),hex(0x08000000+len(b)-1),hashlib.sha256(b).hexdigest())
