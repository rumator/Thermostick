from unicorn import Uc,UC_ARCH_ARM,UC_MODE_MCLASS,UC_MODE_THUMB,UC_HOOK_MEM_WRITE,UC_HOOK_MEM_READ,UC_PROT_READ,UC_PROT_EXEC
from unicorn.arm_const import UC_ARM_REG_PC,UC_ARM_REG_R0,UC_ARM_REG_R1,UC_ARM_REG_R2,UC_ARM_REG_R3,UC_ARM_REG_LR,UC_ARM_REG_SP
from pathlib import Path
import struct,os,subprocess,shutil
os.chdir(Path(__file__).resolve().parents[1])
nm=shutil.which("arm-none-eabi-nm") or next(Path("C:/ST").glob("STM32CubeIDE*/STM32CubeIDE/plugins/*gnu-tools*/tools/bin/arm-none-eabi-nm.exe"))
symbols={l.split()[2]:int(l.split()[0],16) for l in subprocess.check_output([nm,'artifacts/thermostick-223.elf'],text=True).splitlines() if len(l.split())==3}
data=Path('artifacts/thermostick-223.bin').read_bytes()
sp,pc=struct.unpack_from('<II',data,0x2800)
u=Uc(UC_ARCH_ARM,UC_MODE_MCLASS|UC_MODE_THUMB)
for a,n in [(0x20000000,20480),(0xe000e000,4096),(0x50000000,8192),(0x40021000,4096),(0x40007000,4096),(0x40002000,8192),(0x1ff80000,4096),(0x40005000,8192),(0x40010000,4096),(0x40012000,4096)]:u.mem_map(a,n)
u.mem_map(0x08000000,196608,UC_PROT_READ|UC_PROT_EXEC)
u.mem_write(0x08000000,data)
u.mem_protect(0x0800f000,0x21000,3)
u.mem_map(0x40022000,4096)
u.mem_write(0x20000000,b'\xa5'*20480)
def wr(a,v):u.mem_write(a,struct.pack('<I',v))
def rd(a):return struct.unpack('<I',u.mem_read(a,4))[0]
wr(0x40021050,0x50300)
wr(0x4000280c,0x30)
wr(0x40002804,0x269217)
wr(0x1ff80078,1661)
wr(0x40012400,9)
sensor_raw=22408
wr(0x40012440,22408)
wr(0x40021000,4)
wr(0x40021008,2)
wr(0x4002100c,4)
calendar_test=False
relative_test=False
ticks=0
limit=7
def hook(u,access,a,size,value,ctx):
    global ticks
    if a==0x4000280c and relative_test:wr(a,rd(a)|0x60)
    elif a==0x4000280c and calendar_test:wr(a,rd(a)|0x70)
    elif a==0x40022018:wr(a,8)
    elif a==0x40022004:wr(a,4)
    elif a==0x40002800:
        ticks+=1
        sec=min(ticks//40,limit);wr(a,(0 if relative_test else 0x121600)+(sec//10)*16+sec%10)
    elif a==0x40012400:wr(a,9)
    elif a==0x40012440:wr(a,25230 if rd(0x40012428)==1<<17 else sensor_raw)
    elif a==0x40012408:wr(a,rd(a)&0x7fffffff)
    elif a==0x40002408:wr(a,0x3b)
for a in [0x40012400,0x40012440,0x4000280c,0x40022018,0x40022004,0x40002800,0x40012408,0x40002408]:u.hook_add(UC_HOOK_MEM_READ,hook,begin=a,end=a+3)
def advance(u,access,a,size,value,ctx):
    wr(a,0x10005);wr(0x40005c44,512)
u.hook_add(UC_HOOK_MEM_READ,advance,begin=0xe000e010,end=0xe000e013)
u.emu_start(pc,0,count=1200000)
print(hex(u.reg_read(UC_ARM_REG_PC)),rd(sp),rd(sp+84),rd(sp+88))
assert rd(sp)==4 and rd(sp+84)==8 and rd(sp+88)==100 and rd(sp+76)==241
assert rd(0x40005c58)==0x8000
def sector(i):
    for reg,val in [(UC_ARM_REG_R0,symbols['box']),(UC_ARM_REG_R1,i),(UC_ARM_REG_R2,0x20004000),(UC_ARM_REG_LR,0x08000001)]:u.reg_write(reg,val)
    u.emu_start(symbols['ts_read']|1,0x08000000,count=800000)
    assert u.reg_read(UC_ARM_REG_R0)==1
    return bytes(u.mem_read(0x20004000,512))
assert sector(99)[32:43]==b'START   HTM'
assert 3150<rd(0x20004fa0)<3170
size=struct.unpack_from('<I',sector(99),60)[0]
html=b''.join(sector(i) for i in range(5299,5299+size//512))
assert html.startswith(Path('board/packed.htm').read_bytes()) and html.count(b'+0024,1')==4
Path('artifacts/snapshot.htm').write_bytes(html)
assert b'INTERVAL=1\r\n' in sector(229)
assert sector(232).count(b'+0024,1')==4
assert rd(0x0800fe00)==0x31474c54
u.mem_write(0x20000000,b'\xa5'*20480)
ticks=300
u.emu_start(pc,0,count=1200000)
assert rd(sp)==4 and rd(sp+84)==8 and rd(sp+88)==180
# Exercise debounce and long-press logic with synthetic SysTick wraps.
def button(level,cycles):
    wr(0x50001c10,level)
    u.emu_start(u.reg_read(UC_ARM_REG_PC)|1,0,count=cycles)
    return rd(0x20004f78)
assert button(1,12000)==0 and button(0,12000)==0
assert button(1,450000)==1 and button(1,450000)==1
assert button(0,12000)==1 and button(1,450000)==0
print('PASS short tap, one pause per hold, resume')
button(0,120000)
for taps in range(1,6):
    for j in range(taps):
        button(1,13000);button(0,13000)
    button(0,120000)
    assert rd(0x20004fa4)==taps
print('PASS one through five taps')

assert sector(232).count(b'+0024,1')==8
print('PASS boot from read-only code, RTC, LCD, ADC, USB, frozen CSV, HTML and log recovery')


# Synthetic profiles exercise the linked board code, without touching USB or SWD.
import zlib
def profile(mode,alarm=1,name=b"Test",high=80,delay=0,latch=1):
    values=[0,60,mode,1,0,int(mode!=1),0,0,int(mode!=1),alarm,20,high if alarm else 80,delay if alarm else 300,5,latch,0,15,1,0,0,1,0,1]
    raw=struct.pack('<24s23i',name,*values)
    header=struct.pack('<4I',0x31534d54,0x10000,1,len(raw))
    return header+raw+struct.pack('<II',zlib.crc32(header[4:]+raw),0xfffffffe)
def boot_at(start,end,cycles=1600000):
    global ticks,limit
    ticks=start*40;limit=end
    u.mem_write(0x20000000,b'\xa5'*20480)
    wr(0x50001c10,0)
    u.emu_start(pc,0,count=cycles)
    assert rd(sp)==4,hex(rd(sp))
def lcd():
    return [rd(0x40002414+8*i)&0xffff for i in range(4)]
def icons():
    _,a,b,c=lcd()
    return (a&1,b&1,c&1,a>>15)
def display_case(name,mode=0,alarm=1,high=300,delay=0,end=7,latch=1):
    u.mem_write(0x0800fc00,bytes(0x8400))
    u.mem_write(0x0800fc00,profile(mode,alarm,name,high,delay,latch))
    boot_at(0,end)
off=(0,0,0,0)
display_case(b'Test',alarm=0)
assert icons()==off,icons()
display_case(b'Test')
assert icons()==(0,1,1,0),icons()
display_case(b'Test',mode=2,high=80,delay=20)
assert icons()==(1,0,1,0),icons()
limit=8
button(0,240000)
assert icons()==off,icons()
display_case(b'Test',mode=1,alarm=0)
assert icons()==off
# Decode the four digit masks independently of the indicator bits.
def read_mode(frame):
    assert frame[1]&0x8000 and not ((frame[1]|frame[2]|frame[3])&1),frame
    assert not frame[0]&1 and not (frame[2]|frame[3])&0x8000
    return tuple(sum(((frame[c]>>(hi if j in (1,2,6) else lo))&1)<<j
                     for j,c in enumerate([0,0,2,3,2,1,1]))
                 for lo,hi in [(1,5),(6,10),(11,12),(13,14)])
for mode,expected in enumerate([(56,92,61,0),(120,118,80,0),(119,56,80,0),(124,56,119,57)]):
    frames=[]
    hook_lcd=u.hook_add(UC_HOOK_MEM_WRITE,lambda *a:frames.append(lcd()),begin=0x40002408,end=0x4000240b)
    display_case(b'Test',mode=mode,alarm=int(mode!=1))
    u.hook_del(hook_lcd)
    assert any(read_mode(f)==expected for f in frames if f[1]&0x8000 and f[0]!=65535),(mode,[read_mode(f) for f in frames if f[1]&0x8000 and f[0]!=65535])
    assert icons()[3]==0
    for _ in range(6):
        button(1,13000);button(0,13000)
    button(0,120000)
    assert rd(0x20004fa4)==6
    limit=8
    button(0,240000)
    assert read_mode(lcd())==expected
    limit=11
    button(0,240000)
    assert icons()[3]==0 and rd(0x20004f88)==0
for latch in (0,1):
    display_case(b'Test',high=230,latch=latch)
    assert icons()==(1,0,1,0)
    sensor_raw=24500
    limit=8
    button(0,240000)
    assert rd(sp+76)<225 and rd(0x20004f88)&255==0
    assert icons()==((1,0,1,0) if latch else (0,1,1,0))
    button(1,13000);button(0,13000)
    limit=9
    button(0,240000)
    assert icons()==(0,1,1,0)
    sensor_raw=22408
print('PASS LCD four profile legends, six taps, check, pending blink and disabled alarms')
for mode in (0,1,2,3):
    u.mem_write(0x0800fc00,bytes(0x8400))
    u.mem_write(0x0800fc00,profile(mode,int(mode!=1)))
    boot_at(0,7)
    assert icons()==(off if mode==1 else (1,0,1,0)),(mode,icons())
    assert rd(0x20004f94)==8,(mode,rd(0x20004f94))
    assert rd(sp+84)==(8 if mode in (0,3) else 0)
    assert (b' RUN' if mode in (0,3) else b' LIVE') in sector(231)
    assert rd(0x20004f98)==int(mode!=1)
    if mode==3:
        boot_at(8,19)
        assert rd(0x20004f9c)==1 and rd(sp+84)==13,(rd(0x20004f9c),rd(sp+84))
        boot_at(20,25)
        assert rd(sp+84)==13 and rd(0x20004f78)==1
        assert b'FROZEN' in sector(231)
    assert b'EVENTS  CSV' in sector(99)
    assert (b'HIGH' in sector(5199))==(mode!=1)
print('PASS four modes, alarm history, reset during post-trigger capture and frozen restart')
u.mem_write(0x0800fc00,bytes(0x8400))
# Simulate a wrapped journal with one torn entry and verify FAT sectors.
u.mem_write(0x0800fc00,profile(1,0))
for i in range(96):
    seq=i+1 if i>=8 else i+97
    payload=struct.pack('<III',seq,1700000000+seq,(3+seq%3)<<16|123)
    crc=0 if seq==56 else zlib.crc32(payload)|1
    u.mem_write(0x08017600+16*i,payload+struct.pack('<I',crc))
boot_at(0,7)
payload=b''.join(sector(5199+i) for i in range(6)).rstrip(b'\0')
assert len(payload)==96*28
assert [int(line[:10])-1700000000 for line in payload.splitlines()[1:]]==[n for n in range(9,105) if n!=56]
assert b'LOW' in payload and b'RECOVERY' in payload and b'HIGH' in payload
print('PASS event ring order, CRC rejection and CSV sector splits')
u.mem_write(0x0800fc00,bytes(0x8400))
limit=7
# Full ring in emulation only. Deliberately future-dated so boot cannot append.
import zlib
u.mem_write(0x20000000,b'\xa5'*20480)
for j in range(220):
    head=struct.pack('<4I',0x31474c54,j+1,1700000000+26*j,1)
    u.mem_write(0x0800fe00+128*j,head+struct.pack('<II',zlib.crc32(head),0)+struct.pack('<HH',j,65535-j)*26)
boot_at(0,4,7000000)
assert rd(0x08018000)==0x31474c54 and rd(0x08018004)==221
assert rd(0x08016c00)==0 and rd(0x08017600)==0
print("PASS first new page in bank two")
for j in range(987):
    head=struct.pack('<4I',0x31474c54,j+1,1900000000+26*j,1)
    page=head+struct.pack('<II',zlib.crc32(head),0)+struct.pack('<HH',j,65535-j)*26
    u.mem_write(0x0800fe00+128*j+(0x1400 if j>=220 else 0),page)
u.emu_start(pc,0,count=30000000)
print(hex(u.reg_read(UC_ARM_REG_PC)),rd(sp),rd(sp+84),rd(sp+88))
assert rd(sp)==4 and rd(sp+84)==25662
assert sector(232+1002).rstrip(b'\0').endswith(b'1900025661;+0098,6\r\n')
print('PASS 25662-sample snapshot, final CSV sector')

# Unresponsive RTC initialization must leave the volume readable.
u.mem_write(0x20000000,b'\xa5'*20480)
wr(0x4000280c,0)
wr(0x40021050,0x200)
u.emu_start(pc,0,count=30000000)
assert rd(sp)==4 and rd(0x20004f80)==2 and b'TIME.TXT' in sector(231)
assert rd(0x40021050)&0x50300==0x50300
def calendar(t):
    u.reg_write(UC_ARM_REG_R0,t)
    u.reg_write(UC_ARM_REG_LR,0x08000001)
    u.emu_start(symbols['set_calendar']|1,0x08000000,count=800000)
    return u.reg_read(UC_ARM_REG_R0)
calendar_test=True
from datetime import datetime,timezone
for y,m,d in [(2028,2,29),(2026,12,17),(2099,12,31),(2001,1,1)]:
    dt=datetime(y,m,d,23,58,47,tzinfo=timezone.utc)
    assert calendar(int(dt.timestamp()))
    assert rd(0x40002800)==0x235847
    assert rd(0x40002804)==(int(dt.strftime('%y%m%d'),16)|(dt.isoweekday()<<13))
assert not calendar(0)
print('PASS failed RTC initialization blocks logging, USB time prompt, leap day and BCD weekday')

# Test the maintenance commands only in the emulator.
def erase(u,access,a,size,value,ctx):
    if not value and not a%128:u.mem_write(a,bytes(128))
u.hook_add(UC_HOOK_MEM_WRITE,erase,begin=0x0800fb00,end=0x0802ffff)
def invoke(name,*args):
    u.reg_write(UC_ARM_REG_SP,sp)
    for reg,v in zip([UC_ARM_REG_R0,UC_ARM_REG_R1,UC_ARM_REG_R2,UC_ARM_REG_R3],args):u.reg_write(reg,v)
    u.reg_write(UC_ARM_REG_LR,0x08000001)
    u.emu_start(symbols[name]|1,0x08000000,count=4000000)
    assert u.reg_read(UC_ARM_REG_PC)==0x08000000
    return u.reg_read(UC_ARM_REG_R0)
def delete_files(entries,overflow=False):
    """Simulate FAT16 unlink, including both FAT copies, entirely in Unicorn."""
    invoke('snapshot')
    root=sector(99)
    saved=bytes(u.mem_read(0x0800fb00,0x20500))
    original={i:sector(i) for i in [229,231,232,5199,5299]}
    def write(lba,buf):
        u.mem_write(0x20004100,bytes(buf))
        return invoke('ts_write',symbols['box'],lba,0x20004100)
    directory=bytearray(root)
    fats={}
    for entry in entries:
        off=entry*32
        assert root[off] not in (0,229)
        directory[off]=0xe5
        cluster=struct.unpack_from('<H',root,off+26)[0]
        while cluster<0xfff8:
            assert cluster>=2
            lba=1+cluster//256
            if lba not in fats:fats[lba]=bytearray(sector(lba))
            pos=2*(cluster%256)
            cluster=struct.unpack_from('<H',fats[lba],pos)[0]
            fats[lba][pos:pos+2]=bytes(2)
    assert write(99,directory) and sector(99)==directory
    ok=all(write(lba+offset,buf) for lba,buf in fats.items() for offset in (0,49))
    assert bool(ok)!=overflow
    if ok:
        for lba,buf in fats.items():assert sector(lba)==sector(lba+49)==buf
    result=invoke('ts_eject',symbols['box'],symbols['view'],0x20004100,0x20004110)
    assert result==(2 if overflow else 1),result
    assert not rd(symbols['request'])
    invoke('snapshot')
    assert sector(99)==root
    assert all(sector(i)==v for i,v in original.items())
    assert bytes(u.mem_read(0x0800fb00,len(saved)))==saved
def submit(file,s):
    invoke('snapshot')
    root=bytearray(sector(99))
    root[192:204]=file+b' TXT'+bytes([32])
    struct.pack_into('<HI',root,218,3,len(s))
    fat=bytearray(sector(1));fat[6:8]=b'\xff\xff'
    for i,buf in [(99,root),(1,fat),(102,s.ljust(512,b'\0'))]:
        u.mem_write(0x20004100,bytes(buf))
        assert invoke('ts_write',symbols['box'],i,0x20004100)
    return invoke('ts_eject',symbols['box'],symbols['view'],0x20004100,0x20004110)
submit(b'LABEL  ',b'TEST_1')
assert bytes(u.mem_read(symbols['volume'],11))==b'TEST_1     '
submit(b'UPDATE ',b'USB-UPDATER')
assert rd(symbols['request'])==2
submit(b'CLEAR  ',b'WRONG')
assert not rd(symbols['request'])
before=bytes(u.mem_read(0x0800fc00,0x20400))
submit(b'CLEAR  ',b'ERASE-THERMOSTICK')
assert rd(symbols['request'])==1 and before==bytes(u.mem_read(0x0800fc00,len(before)))
assert invoke('commit_service',symbols['volume'],1)
# Simulate a reset after the first page was erased.
u.mem_write(0x0800fe00,bytes(128))
u.mem_write(0x20000000,bytes(20480))
ticks=0
u.emu_start(pc,0,count=10000000)
print(rd(sp),sector(99)[:11])
assert bytes(u.mem_read(0x0800fc00,512))==before[:512]
assert bytes(u.mem_read(0x08016c00,2560))==before[0x7000:0x7a00]
print('after wipe',rd(sp+84),hex(rd(0x0800fe00)),hex(rd(0x08017600)),hex(rd(0x08017c00)),hex(rd(0x08018000)),hex(rd(sp+112)))
assert 1<=rd(sp+84)<=8 and rd(0x0800fe00)==0x31474c54 # AUTO_START creates a new log
assert not any(u.mem_read(0x0800fe18+4*rd(sp+84),0x6de8-4*rd(sp+84))) and not any(u.mem_read(0x08017600,0x18a00))
assert sector(99)[:11]==b'TEST_1     '
print('PASS label, update command, staged erase, interrupted wipe, settings and reserved area')

# RTC with working oscillator but lost backup domain.
u.mem_write(0x0800fb00,bytes(0x20500))
u.mem_write(0x0800fc00,profile(0,1))
wr(0x40002804,0x269217)
wr(0x40002850,0)
boot_at(0,6)
assert rd(sp+84)==7
relative_test=True
def lose_power():
    wr(0x40002850,0);wr(0x4000280c,0);wr(0x40002804,0);wr(0x40021050,0x200)
    boot_at(0,6,3000000)
    assert rd(0x20004f80)==2 and b'REL /' in sector(231)
    assert rd(0x20004f78)==0
lose_power()
assert rd(0x20004fa8)==1 and rd(sp+84)==14
assert b'R001000000' in sector(232) and b'R001000000' in sector(5199)
wr(0x4000280c,0x30)
boot_at(7,9)
assert rd(0x20004fa8)==1 and rd(sp+84)==17
lose_power()
assert rd(0x20004fa8)==2 and rd(sp+84)==24
invoke('snapshot')
assert b'R002000006' in sector(232)
# Reproduce the short directory entry observed on Windows. Restore the
# emulated state before the independent TIME.TXT recovery scenario.
saved_windows=[(a,bytes(u.mem_read(a,n))) for a,n in [(0x20000000,20480),(0x0800fb00,0x20500),(0x40002800,128)]]
def win_dir(entry):
    root=bytearray(sector(99))
    root[256:288]=entry
    u.mem_write(0x20004100,bytes(root))
    assert invoke('ts_write',symbols['box'],99,0x20004100)
entry=b'SYSTEM~1   '+bytes.fromhex('16001bd591925d925d0000d691925d020000000000')
for bad in (b'OTHER   '+entry[8:],entry[:11]+bytes([32])+entry[12:],entry[:16]+bytes(2)+entry[18:],entry[:14]+bytes([255,255])+entry[16:]):
    win_dir(bad)
    assert rd(0x40002850)!=0
assert b'UTC_OFFSET=+01:00' in sector(229)
win_dir(entry)
assert rd(0x40002850)==0 and rd(0x40002800)==0x171442,hex(rd(0x40002800))
assert rd(0x40002804)&0xff1f3f==0x261218
win_dir(entry[:14]+bytes(2)+entry[16:])
assert rd(0x40002800)==0x171442
for a,buf in saved_windows:u.mem_write(a,buf)
print('PASS Windows FAT clock seed, invalid dates, local to UTC and duplicate protection')
assert not invoke('synchronize',1000000000)
assert rd(0x20004f80)==3
submit(b'TIME   ',b'UTC=2026-12-18T00:00:00Z')
target=rd(0x20004100)
assert target==int(datetime(2026,12,18,tzinfo=timezone.utc).timestamp())
assert invoke('synchronize',target)
assert not rd(0x40002850)
relative_test=False
wr(0x4000280c,0x30)
boot_at(0,5)
assert not rd(0x20004fa8) and rd(sp+84)>24
invoke('snapshot')
csv=sector(232)+sector(233)
assert b'R001000000' in csv and b'R002' not in csv
assert ('E%09X'%(target-6)).encode() in csv and ('E%09X'%target).encode() in csv
assert ('E%09X'%(target-6)).encode() in sector(5199)
size=struct.unpack_from('<I',sector(99),60)[0]
Path('artifacts/relative.htm').write_bytes(b''.join(sector(i) for i in range(5299,5299+size//512)))
print('PASS RTC loss, reset continuity, second battery loss, stale clock rejection, TIME.TXT, persistent estimates and alarms')
wr(sp+20,1)
assert invoke('link_activity',512,5000)==1
assert invoke('link_activity',0,4999)==1
assert invoke('link_activity',0,5000)==2
assert invoke('link_activity',0x8000,5000)==1
print('PASS active host, five second idle threshold, automatic Eco and USB wake')

def cmd(op,x=0,y=0,extra=b''):
    u.mem_write(0x20004100,(struct.pack('<2sBBII',b'TS',op,7,x,y)+extra).ljust(64,b'\0'))
    return invoke('command20',0x20004100)
assert not cmd(0)
assert not cmd(2)
assert not cmd(1)
assert cmd(4,1700000000,1600000000)
assert not cmd(4,0,0,b'\x03')
assert rd(symbols['options'])==3
cfg=sector(229).rstrip(b'\0').replace(b'Test',b'Beta')
assert len(cfg)<512
for i in range(0,len(cfg),52):
    block=cfg[i:i+52]
    assert not cmd(5,i,len(block),block)
assert cmd(6,len(cfg),0,struct.pack('<I',1))
assert not cmd(6,len(cfg),zlib.crc32(cfg),struct.pack('<I',1))
assert cmd(7,1)==7
assert not cmd(7,2)
assert cmd(7,2)==7
assert not cmd(7,3)
print('PASS HID rollback and stale generation')
print('PASS HID commands, schedule validation, config CRC rejection and commit')
boot_at(8,28,4000000)
assert rd(symbols['options'])==3
invoke('snapshot')
n=rd(sp+84)
payload=b''.join(sector(232+j) for j in range((n*20+531)//512)).rstrip(b'\0')
assert payload.count(b'+0024,1')==n
assert n>42 and rd(0x0800fe00)==0x31474c54
boot_at(29,31,3000000)
assert rd(sp+84)>=n
# One absolute reading plus 25 groups of 5 signed differences in each page.
u.mem_write(0x0800fe00,bytes(0x20200))
def group_word(values):
    w=(len(values)<<25)+sum((v+16)<<(i*5) for i,v in enumerate(values))
    c=w
    for shift in [16,8,4]:c^=c>>shift
    return struct.pack('<I',w|((~c&15)<<28))
for i in range(987):
    head=struct.pack('<4I',0x32474c54,i+1,1900000000+126*i,1)
    pg=head+struct.pack('<IIHH',zlib.crc32(head),0,240,65535-240)+group_word([-16,-1,0,1,15])*25
    u.mem_write(0x0800fe00+128*i+(0x1400 if i>=220 else 0),pg)
boot_at(0,5,120000000)
assert rd(sp+84)==124362 and rd(sp+88)==2487260
assert sector(232+4857).rstrip(b'\0').endswith(b'1900124361;+0025,5\r\n')
assert b'1900065536;' in sector(232+(65537*20)//512)
assert b'1900000001;+0022,4' in sector(232)
print('PASS mixed history, compression, 124362 readings, 16-bit index boundary and last CSV sector')

delete_files([4])
delete_files(range(1,6))
print('PASS large CSV and full directory deletion, original log intact on remount')
for sensor_raw in [0,65535,22408]:
    u.mem_write(0x0800fb00,bytes(0x20500))
    u.mem_write(0x0800fc00,profile(0,0))
    wr(0x40002850,0)
    boot_at(0,5,3000000)
    assert rd(sp+80)==(4 if sensor_raw!=22408 else 0)
    assert (b'SENSOR ERROR' in sector(231))==(sensor_raw!=22408)
    if sensor_raw!=22408:assert not rd(sp+84)
print('PASS ADC extremes and clean boot')
def apply_profile(data,g):
    for i in range(0,len(data),52):
        part=data[i:i+52]
        assert not cmd(5,i,len(part),part)
    assert not cmd(6,len(data),zlib.crc32(data),struct.pack('<I',g))
def is_paused():
    return u.mem_read(symbols['paused'],1)[0]
assert not cmd(2)
same=sector(229).rstrip(b'\0')
apply_profile(same,1)
assert is_paused()
assert not cmd(3,1900000000) and is_paused()
apply_profile(same.replace(b'AUTO_START=YES',b'AUTO_START=NO').replace(b'USB_LOGGING=YES',b'USB_LOGGING=NO'),1)
assert not cmd(1) and not is_paused()
assert not cmd(3,1900000100) and not is_paused()
wr(sp+20,1)
invoke('link_activity',512,5000)
invoke('snapshot')
assert b'LOGGER STOP' in sector(231)
def telemetry(tag):
    addr=0x20004100
    u.mem_write(addr,struct.pack('<2sBBI',b'TS',0,7,tag).ljust(64,bytes(1)))
    invoke('hid_reply',addr)
    return struct.unpack('<15I',u.mem_read(addr+4,60))
assert telemetry(1)[14]==zlib.crc32(bytes(12))
assert telemetry(0)[14]!=telemetry(1)[14]
assert telemetry(1)[4]&32
invoke('link_activity',0,5000)
assert not telemetry(1)[4]&32
apply_profile(same,2)
invoke('link_activity',512,5000)
wr(0x20004f74,1)
assert telemetry(1)[4]&32
wr(0x20004f74,0)
assert not telemetry(1)[4]&32
assert not cmd(2)
submit(b'TIME   ',b'UTC=2031-01-02T00:00:00Z')
assert invoke('synchronize',rd(0x20004100)) and is_paused()
invoke('snapshot')
print('PASS unchanged profile, clock sync in both directions and USB logging gate')

for entry in range(1,6):delete_files([entry])
delete_files(range(1,6))
print('PASS FAT16 deletion of each file and all five, unchanged flash and restored snapshot')

# Fill the ring and advance time in gaps, forcing a new page each time.
u.mem_write(0x0800fb00,bytes(0x20500))
u.mem_write(0x0800fc00,profile(0,0))
for i in range(987):
    head=struct.pack('<4I',0x31474c54,i+1,1700000000+26*i,1)
    pg=head+struct.pack('<II',zlib.crc32(head),0)+struct.pack('<HH',240,65535-240)*26
    u.mem_write(0x0800fe00+128*i+(0x1400 if i>=220 else 0),pg)
wr(0x40002804,0x269217)
wr(0x40002850,0)
boot_at(0,0,45000000)
wr(sp+20,1)
invoke('link_activity',512,5000)
frozen=sector(232)
seq=telemetry(0)[14]
def advance_gap(second):
    global ticks,limit
    ticks=second*40
    limit=second
    invoke('tick')
    return telemetry(0)
a=advance_gap(3)
assert a[14]==seq+1 and not a[4]&32,a
b=advance_gap(6)
assert b[14]==a[14] and b[4]&32 and sector(232)==frozen,b
invoke('link_activity',0,5000)
c=advance_gap(9)
assert c[14]==a[14]+1 and not c[4]&32,c
print('PASS full ring protects mounted snapshot, blocks RUN and resumes after USB idle')

# Hold the HSI ready flag low and check the bounded fault path.
wr(0x40021000,0)
u.emu_start(pc,0,count=11000000)
assert rd(sp)==0xef
print('PASS missing HSI ready flag reaches fault handler')
