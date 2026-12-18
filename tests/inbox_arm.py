from core_arm import root,build,load,call
from unicorn.arm_const import UC_ARM_REG_R0,UC_ARM_REG_R1
from pathlib import Path
import tempfile
with tempfile.TemporaryDirectory() as d:
    elf=Path(d)/'inbox.elf'
    build(['firmware/'+k+'.c' for k in ['config','recorder','store','log','disk','inbox','msc']]+['tests/inbox.c'],'inbox_main',elf)
    data=(root/'USB/CONFIG.TXT').read_bytes().replace(b'INTERVAL=60\r',b'INTERVAL=301\r').replace(b'OFFSET=0\r',b'OFFSET=-1.3\r')
    for test in [0,1,2,3,5,4,0]:
        u,entry=load(elf)
        u.mem_map(0x08080000,8192)
        payload=data if test!=4 else data+b'INTERVAL=5\n'
        u.mem_write(0x08010000,payload)
        u.reg_write(UC_ARM_REG_R0,len(payload))
        u.reg_write(UC_ARM_REG_R1,test)
        result=call(u,entry)
        assert not result,(test,result)
        if test==4:data+=b'#'+b'x'*(8191-len(data))
print("PASS FAT16 staged writes, reverse order, missing sector, invalid time, loop, duplicate key, 8192-byte import")
