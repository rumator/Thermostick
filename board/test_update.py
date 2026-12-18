from unicorn import Uc,UC_ARCH_ARM,UC_MODE_MCLASS,UC_MODE_THUMB,UC_HOOK_MEM_READ,UC_HOOK_MEM_WRITE
from unicorn.arm_const import UC_ARM_REG_PC,UC_ARM_REG_R0,UC_ARM_REG_R1,UC_ARM_REG_R2,UC_ARM_REG_LR,UC_ARM_REG_SP
from pathlib import Path
import struct,os,subprocess,shutil,sys
os.chdir(Path(__file__).resolve().parents[1])
nm=shutil.which("arm-none-eabi-nm") or next(Path("C:/ST").glob("STM32CubeIDE*/STM32CubeIDE/plugins/*gnu-tools*/tools/bin/arm-none-eabi-nm.exe"))
rescue='--rescue' in sys.argv
if rescue:sys.argv.remove('--rescue')
elf='rescue' if rescue else 'updater'
package='artifacts/LOADER.BIN' if rescue else 'artifacts/FIRMWARE.BIN'
page_path='artifacts/rescue.htm' if rescue else 'artifacts/recovery.htm'
target=0x08003000 if rescue else 0x08006000
meta=0x08005f80 if rescue else 0x0800fa80
magic=0x33425354 if rescue else 0x33555354
symbols={l.split()[2]:int(l.split()[0],16) for l in subprocess.check_output([nm,'artifacts/'+elf+'.elf'],text=True).splitlines() if len(l.split())==3}
data=Path('artifacts/thermostick-240.bin').read_bytes()
fw=Path(package).read_bytes()
u=Uc(UC_ARCH_ARM,UC_MODE_MCLASS|UC_MODE_THUMB)
for a,n in [(0x20000000,20480),(0x40022000,4096),(0x08000000,196608)]:u.mem_map(a,n)
u.mem_write(0x08000000,data)
for addr in (0x40012000,0x40010000,0x40021000,0x1ff80000,0xe000e000,0x40003000,0x50001000,0x40005000):
 u.mem_map(addr,4096)
def wr(a,v):u.mem_write(a,struct.pack('<I',v))
def rd(a):return struct.unpack('<I',u.mem_read(a,4))[0]
wr(0x1ff80078,1600)
raw=24000
def adc(u,access,a,size,value,ctx):
 if a==0x40012408:wr(a,0)
 if a==0x40012400:wr(a,9)
 if a==0x40012440:wr(a,raw)
u.hook_add(UC_HOOK_MEM_READ,adc,begin=0x40012400,end=0x40012440)
def invalidate():
 u.mem_write(target,bytes(min(48000,meta-target)))
 if not rescue:u.mem_write(0x0800fe00,bytes(0x6d80))
def reset():u.mem_write(0x20000000,bytes(20480))
burst=[]
def flash(u,access,a,size,value,ctx):
 if access==16:u.mem_write(a,struct.pack('<I',8 if a==0x40022018 else 4))
 else:
  assert target<=a<meta+128 or (not rescue and 0x0800fe00<=a<0x08016b80),hex(a)
  if not meta<=a<meta+128 and (burst or value or a%128 or u.reg_read(UC_ARM_REG_PC)>=0x20000000):
   burst.append(value)
   if len(burst)==16:
    pending.append((a,struct.pack('<16I',*burst)))
    burst.clear()
  elif not value and not a%128:u.mem_write(a,bytes(128))
# Commit the buffered 16 words after the last store has retired.
def writeback(u,access,a,size,value,ctx):
 if pending:
  base,buf=pending.pop()
  u.mem_write(base,buf)
pending=[]
u.hook_add(UC_HOOK_MEM_READ,writeback,begin=0x40022018,end=0x4002201b)
u.hook_add(UC_HOOK_MEM_READ,flash,begin=0x40022004,end=0x40022018)
u.hook_add(UC_HOOK_MEM_WRITE,flash,begin=0x08000000,end=0x0802ffff)
def call(name,a=0,b=0,c=0):
 for reg,v in [(UC_ARM_REG_R0,a),(UC_ARM_REG_R1,b),(UC_ARM_REG_R2,c),(UC_ARM_REG_LR,0x08000001),(UC_ARM_REG_SP,0x20004f00)]:u.reg_write(reg,v)
 u.emu_start(symbols[name]|1,0x08000000,count=15000000)
 assert u.reg_read(UC_ARM_REG_PC)==0x08000000
 return u.reg_read(UC_ARM_REG_R0)
import zlib
ptr=0x20004000
def send(op,x=0,bad=False):
 p=bytearray(64)
 struct.pack_into('<2sBBI',p,0,b'TS',op,7,x)
 if op==17:struct.pack_into('<5I',p,8,*struct.unpack_from('<II',fw,8),0x073c0001,magic,0x30001)
 if op==18:
  k=x//8*512+32+48*(x%8)
  p[8:56]=fw[k:k+48]
 struct.pack_into('<I',p,60,zlib.crc32(p[:60])^bad)
 u.mem_write(ptr,bytes(p))
 call('hid_reply',ptr)
 r=u.mem_read(ptr,64)
 assert zlib.crc32(r[:60])==struct.unpack_from('<I',r,60)[0]
 if op==18 and not r[2]:assert struct.unpack_from('<I',r,8)[0]==x+1
 return not r[2]
assert call('valid') and send(16)
assert rd(ptr+12)==0x30001 and rd(ptr+16)==magic and rd(ptr+32)==0x302
assert not call('route',1)
for _ in range(3):assert call('route')==rd(target+4)
assert not call('route') and u.mem_read(symbols['locked'],1)==bytes([1])
reset()
wr(0xe000e010,65536)
# Read all four LCD commons from the compiled bootloader.
u.mem_map(0x40002000,4096)
def check_lcd(glyphs,indicator=0):
 u.mem_write(symbols['lcd_ok'],b'\x01')
 wr(0x40002408,0x31)
 call('boot_poll')
 assert rd(0x40002408)==4
 expected=[0,int(indicator==1),int(indicator==2),int(bool(indicator))]
 for mask,lo,hi in zip(glyphs,[1,6,11,13],[5,10,12,14]):
  for bit,common in enumerate([0,0,2,3,2,1,1]):
   if mask&(1<<bit):expected[common]|=1<<(hi if bit in (1,2,6) else lo)
 assert [rd(0x40002414+8*i) for i in range(4)]==expected
wr(symbols['screen'],0 if rescue else 1)
check_lcd([124,56,94,119 if rescue else 124])
assert not send(19)
check_lcd([121,80,80,0],1)
assert send(17)
check_lcd([62,115,94,0])
wr(symbols['started'],350)
check_lcd([62,63,63,63])
reset()
wr(symbols['elapsed'],89999)
call('boot_poll')
assert u.mem_read(symbols['done'],1)==bytes([1])
reset()
call('boot_poll')
wr(0x50001c10,1)
for _ in range(50):call('boot_poll')
wr(0x50001c10,0)
call('boot_poll')
assert u.mem_read(symbols['done'],1)==bytes([1])
reset()
for raw in (0,16000,30000):
 assert not send(17) and u.mem_read(ptr+2,1)==bytes([5]) and call('valid')
raw=24000
assert send(17) and rd(ptr+20)==3200
for i in range(7):assert send(18,i) and send(18,i)
raw=30000
assert not send(18,7) and call('valid')
raw=24000
print('PASS',elf,'three failed handoffs, timeout, manual exit, voltage gates and ACK retry')
magic^=0x00170000
assert not send(17) and u.mem_read(ptr+2,1)==bytes([3])
magic^=0x00170000
assert not send(17,1) and not send(18,0) and send(17)
assert not send(18,1) and not send(18,0,True) and not send(19) and call('valid')
invalidate()
for i in range(8):assert send(18,i) and send(18,i)
assert not call('valid') and not send(19) and not call('route')
wr(symbols['elapsed'],89999)
call('boot_poll')
assert not u.mem_read(symbols['done'],1)[0]
reset()
assert not call('valid') and not send(18,8)
assert send(17)
for i in range(len(fw)//64):
 assert send(18,i),i
 if i in (15, len(fw)//128, len(fw)//64-2):
  assert rd(meta)==0 and not call('valid') and not send(19)
  assert bytes(u.mem_read(0x08000000,target-0x08000000))==data[:target-0x08000000]

wr(symbols['started'],350)
check_lcd([62,6,63,63])
assert call('valid') and send(19)
check_lcd([94,92,84,121],2)
print('PASS',elf,'LCD stage, error, start, 0/100 percent and success')
assert bytes(u.mem_read(0x08000000,len(data)))==data
# Model an interrupted manifest commit. The last word alone authorizes boot.
for off in (0,4,8):
 value=rd(meta+off)
 wr(meta+off,0)
 assert not call('valid')
 wr(meta+off,value)
assert call('valid')
# Abort an otherwise valid stream with an incorrect overall checksum.
original=fw
fw=bytearray(fw)
fw[12]^=1
reset()
assert send(17)
for i in range(len(fw)//64-1):assert send(18,i)
assert not send(18,len(fw)//64-1) and u.mem_read(ptr+2,1)==bytes([8])
fw=original
assert call('valid')
print('PASS',elf,'manifest tears, wrong stage, header limits and incorrect final checksum')
def sector(i):
 assert call('ts_read',0,i,ptr)
 return bytes(u.mem_read(ptr,512))
assert sector(35)[32:43]==b'START   HTM'
page=Path(page_path).read_bytes()
assert b''.join(sector(i) for i in range(37,37+(len(page)+511)//512))[:len(page)]==page
print('PASS HID tag, CRC, sequence, interrupted update, retry, full flash and recovery page')

# Optional integration test. Route real Chromium reports directly into the ARM code.
import sys
if len(sys.argv)>1:
 from playwright.sync_api import sync_playwright,expect
 uid=2077607535
 def initialize(tag):
  reset()
  u.mem_write(symbols['tag'],struct.pack('<I',tag))
  invalidate()
 def report(packet):
  assert len(packet)==64
  u.mem_write(ptr,bytes(packet))
  call('hid_reply',ptr)
  return list(u.mem_read(ptr,64))
 with sync_playwright() as pw:
  browser=pw.chromium.launch(executable_path=sys.argv[1])
  tab=browser.new_page(offline=True)
  errors=[]
  tab.on('pageerror',lambda e: errors.append(str(e)))
  tab.on('dialog',lambda dialog:dialog.accept())
  tab.expose_function('arm',report)
  tab.add_init_script('''{
   let dropped=false;
   const loader={async open(){},async close(){},async sendReport(_,cmd){
    const r=Uint8Array.from(await arm([...cmd]));
    if(cmd[2]===18&&!dropped){r[30]^=1;dropped=true;window.retried=true}
    this.oninputreport({data:new DataView(r.buffer)})
   }};
   const dev={vendorId:0xcafe,productId:0x4075,collections:[{usagePage:0xff31}],
    async open(){this.opened=true},async sendReport(_,cmd){
     const r=cmd.slice(),v=new DataView(r.buffer);
     if(cmd[2]===10||cmd[2]===12)window.update=[cmd[2],v.getUint32(4,true),v.getUint32(8,true)];
     r[2]=0;v.setUint32(60,2077607535,true);
     this.oninputreport({data:v})
    }};
   const events=new EventTarget();
   events.getDevices=async()=>[dev];events.requestDevice=async({filters})=>{window.pid=filters[0].productId;return [loader]};
   Object.defineProperty(navigator,'hid',{value:events})
  }''')
  initialize(uid^1)
  tab.goto(Path('artifacts/snapshot.htm').resolve().as_uri())
  tab.wait_for_selector('#signal')
  tab.locator('nav button').nth(1).click()
  tab.set_input_files('#firmware',dict(name='bad.bin',mimeType='application/octet-stream',buffer=bytes(len(fw))))
  expect(tab.locator('#service [role=status]')).to_contain_text('TSU3',timeout=30000)
  assert tab.is_disabled('#update')
  tab.set_input_files('#firmware',package)
  tab.click('#update')
  tab.wait_for_selector('#transfer')
  assert tab.evaluate('window.update')==[12 if rescue else 10,uid,0x32555354]
  tab.click('#transfer')
  expect(tab.locator('#service [role=status]')).to_contain_text('USB ID',timeout=30000)
  assert not call('valid')
  initialize(uid)
  tab.click('#transfer')
  expect(tab.locator('#service [role=status]')).to_contain_text('Restart',timeout=30000)
  assert call('valid') and tab.evaluate('window.retried') and tab.evaluate('window.pid')==(0x4077 if rescue else 0x4076)
  initialize(0)
  tab.goto(Path(page_path).resolve().as_uri())
  tab.set_input_files('input',package)
  tab.click('button')
  expect(tab.locator('body')).to_contain_text('Restart',timeout=30000)
  assert call('valid') and not errors,errors
  browser.close()
  print('PASS Chromium to ARM bootloader, corrupt file, wrong device, full update and recovery')

if not rescue:subprocess.run([sys.executable,*sys.argv,'--rescue'],check=True)
