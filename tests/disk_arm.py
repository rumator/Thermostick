"""Read the C block device in a Cortex-M0+ emulator and independently walk FAT16."""
from core_arm import root,build,load,call
from unicorn.arm_const import UC_ARM_REG_R0,UC_ARM_REG_R1
from pathlib import Path
import tempfile,struct,hashlib
usb=root/'USB'
out=root/'artifacts'
out.mkdir(exist_ok=True)
with tempfile.TemporaryDirectory() as d:
    elf=Path(d)/'disk.elf'
    build(['firmware/'+k+'.c' for k in ['config','recorder','store','log','disk']]+['tests/disk.c'],'disk_main',elf)
    u,entry=load(elf)
html=(usb/'START.HTM').read_bytes()
u.mem_write(0x08010000,html)
def request(sec,size=0):
    u.reg_write(UC_ARM_REG_R0,sec)
    u.reg_write(UC_ARM_REG_R1,size)
    return call(u,entry)
assert request(0,len(html))
def sector(n):
    assert request(n)==1,n
    return bytes(u.mem_read(0x20003800,512))
image=b''.join(sector(i) for i in range(4133))
assert request(4133)==0 and image[510:512]==b'\x55\xaa'
def u16(b,i):return struct.unpack_from('<H',b,i)[0]
assert u16(image,11)==512 and u16(image,19)*512==len(image)
fat=image[512:18*512]
assert fat==image[18*512:35*512]
files={};seen=set()
for j in range(1,5):
    record=image[35*512+32*j:35*512+32*(j+1)]
    name=record[:8].decode().strip()+'.'+record[8:11].decode().strip()
    size=struct.unpack_from('<I',record,28)[0]
    cluster=u16(record,26)
    data=b''
    while cluster<0xfff8:
        assert 2<=cluster<4098 and cluster not in seen
        seen.add(cluster)
        start=(37+cluster-2)*512
        data+=image[start:start+512]
        cluster=u16(fat,2*cluster)
    assert size<=len(data)<size+512
    files[name]=data[:size]
assert files['START.HTM']==html
assert len(files['PROFILE.CFG'].splitlines())==24
assert b'0000000096' in files['STATUS.TXT']
csv=files['DATA.CSV']
assert csv.splitlines()[0]==b'unix_utc_s;temp__C'
assert len(csv.splitlines())==97
for i,line in enumerate(csv.decode().splitlines()[1:]):
    timestamp,value=line.split(';')
    assert int(timestamp)==1709210096+i*60
    assert round(float(value.replace(',','.'))*10)==(i-10 if i<48 else 86-i)
(out/'simulation').mkdir(exist_ok=True)
for name,data in files.items():(out/'simulation'/name).write_bytes(data)
(out/'ThermoStick-demo.img').write_bytes(image)
print('PASS FAT16',len(image),'bytes, two FAT copies, four files, 96 timestamps and values')
