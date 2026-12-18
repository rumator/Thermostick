"""Link the portable core for Cortex-M0+ and run an ELF with initialized data."""
from pathlib import Path
import tempfile,subprocess,shutil,struct
from unicorn import Uc,UC_ARCH_ARM,UC_MODE_MCLASS,UC_MODE_THUMB
from unicorn.arm_const import UC_ARM_REG_SP,UC_ARM_REG_LR,UC_ARM_REG_PC,UC_ARM_REG_R0
root=Path(__file__).resolve().parents[1]
gcc=shutil.which("arm-none-eabi-gcc") or str(next(Path("C:/ST").glob("STM32CubeIDE*/STM32CubeIDE/plugins/*gnu-tools*/tools/bin/arm-none-eabi-gcc.exe")))
def build(src,entry,dest):
    cmd=[gcc,"-mcpu=cortex-m0plus","-mthumb","-std=c11","-Os","-Wall","-Wextra","-Werror",
         "-Ifirmware","-ffunction-sections","-fdata-sections","-nostartfiles","--specs=nano.specs","--specs=nosys.specs",
         "-Wl,-Ttext=0x08000000,-Tdata=0x20000000,-e,"+entry+",--gc-sections",*src,"-o",dest]
    subprocess.run(cmd,cwd=root,check=True)
    subprocess.run([gcc.replace("gcc.exe","size.exe") if gcc.endswith(".exe") else gcc[:-3]+"size",dest],check=True)
def load(elf):
    raw=elf.read_bytes()
    u=Uc(UC_ARCH_ARM,UC_MODE_MCLASS|UC_MODE_THUMB)
    u.mem_map(0x08000000,192*1024)
    u.mem_map(0x20000000,20*1024)
    start,ph=struct.unpack_from("<II",raw,24)
    size,n=struct.unpack_from("<HH",raw,42)
    for i in range(n):
        typ,offset,address,_,length,mem=struct.unpack_from("<6I",raw,ph+i*size)
        if typ!=1 or not length:continue
        assert address+mem<=0x20004000
        u.mem_write(address,raw[offset:offset+length])
    return u,start
def call(u,start):
    stop=0x0802fffc
    u.reg_write(UC_ARM_REG_SP,0x20005000)
    u.reg_write(UC_ARM_REG_LR,stop+1)
    u.emu_start(start|1,stop,count=150000000)
    assert u.reg_read(UC_ARM_REG_PC)==stop,hex(u.reg_read(UC_ARM_REG_PC))
    return u.reg_read(UC_ARM_REG_R0)
if __name__=="__main__":
    with tempfile.TemporaryDirectory() as d:
        elf=Path(d)/"core.elf"
        build(["firmware/config.c","firmware/store.c","firmware/log.c","firmware/recorder.c","tests/core.c"],"test_main",elf)
        line=call(*load(elf))
        assert not line,("failed C check at line",line)
        print("PASS EEPROM journal, 42 interruption budgets, 140 corrupted bytes, event ring, FLASH rollover, 30 power cuts, time, four modes, alarms and recovery")
