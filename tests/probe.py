from unicorn import Uc,UC_ARCH_ARM,UC_MODE_THUMB,UC_MODE_MCLASS,UC_HOOK_MEM_READ
from unicorn.arm_const import UC_ARM_REG_PC
from pathlib import Path
import struct
import sys
sensor='--sensor' in sys.argv
data=(Path(__file__).resolve().parents[1]/'artifacts'/('sensor-sram.bin' if sensor else 'probe-sram.bin')).read_bytes()
sp,pc=struct.unpack_from('<II',data)
assert sp==0x20004f00 and 0x20000000<pc<0x20004000 and pc&1 and len(data)<0x4000
for clock,ready,expected in [(0,0,0xe1),(0x50200,0,0xe2),(0x50200,0x31,2)]:
    u=Uc(UC_ARCH_ARM,UC_MODE_MCLASS|UC_MODE_THUMB)
    for address,size in [(0x20000000,20480),(0xe000e000,4096),(0x50000000,8192),(0x40021000,4096),(0x40007000,4096),(0x40002000,4096)]:
        u.mem_map(address,size)
    u.mem_write(0x20000000,data)
    def write(a,v):u.mem_write(a,struct.pack('<I',v))
    def read(a):return struct.unpack('<I',u.mem_read(a,4))[0]
    write(0x40021050,clock)
    if sensor:
        u.mem_map(0x40012000,4096)
        write(0x40012400,9)
        def calibrate(*args):write(0x40012408,read(0x40012408)&0x7fffffff)
        u.hook_add(UC_HOOK_MEM_READ,calibrate,begin=0x40012408,end=0x4001240b)
    def sr(*args):
        # Model the observed PWR dependency during initialization and updates.
        powered=read(0x40021038)&(1<<28) and read(0x40007000)&256
        write(0x40002408,ready if powered else 5)
    u.hook_add(UC_HOOK_MEM_READ,sr,begin=0x40002408,end=0x4000240b)
    u.emu_start(pc,0,count=3000000 if expected==0xe2 else 100000)
    assert read(0x20004f04)==expected,hex(read(0x20004f04))
    if expected!=2:
        assert not read(0x40007000)&256
        continue
    if sensor:
        import math
        for second,raw in enumerate([0,65520,20000,21000,32760,55000],1):
            write(0x40012440,raw)
            write(0x40002800,second)
            u.emu_start(u.reg_read(UC_ARM_REG_PC)|1,0,count=90000)
            assert read(0x20004f1c)==raw and read(0x20004f28)==second+1
            assert read(0x50000018)==8 and not read(0x40021034)&512
            if raw in (0,65520):assert read(0x20004f24)==4
            else:
                l=math.log(20000*raw/(65520-raw))
                t=round(10/(0.001150682+0.0002312696*l+9.30711e-8*l**3))-2732
                assert read(0x20004f24)==0 and read(0x20004f20)==t&0xffffffff
        assert read(0x20004f34)==0 and read(0x20004f38)==4
        assert read(0x20003000)==0x31474c54 and read(0x20003008)==3
        assert read(0x20003024)&65535==t&65535
        continue
    for level in [0,1,0]:
        write(0x50001c10,level)
        u.emu_start(u.reg_read(UC_ARM_REG_PC)|1,0,count=90000)
        assert read(0x40007000)&256
        actual=[read(0x40002414+8*i) for i in range(4)]
        assert actual==([0x5c60,0x7400,0x5060,0x840] if level else [0x7441,0x7c00,0xd040,0x3040]),actual
    assert read(0x20004f10)==2
    for second in (1,2):
        write(0x40002800,second)
        u.emu_start(u.reg_read(UC_ARM_REG_PC)|1,0,count=90000)
    assert read(0x20004f14)==4 and read(0x40002414)==0x5c60
print("PASS SRAM sensor, ADC bounds, temperature, GPIO cleanup" if sensor else "PASS SRAM vectors, missing clock, LCD timeout, PH0 transitions and four COM words")
