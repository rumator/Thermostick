from unicorn import Uc,UC_ARCH_ARM,UC_MODE_THUMB,UC_MODE_MCLASS
from unicorn.arm_const import UC_ARM_REG_R0,UC_ARM_REG_R1,UC_ARM_REG_R2,UC_ARM_REG_SP,UC_ARM_REG_LR
from pathlib import Path
import subprocess,shutil,os,struct
os.chdir(Path(__file__).resolve().parents[1])
nm=shutil.which("arm-none-eabi-nm") or next(Path("C:/ST").glob("STM32CubeIDE*/STM32CubeIDE/plugins/*gnu-tools*/tools/bin/arm-none-eabi-nm.exe"))
symbols={l.split()[2]:int(l.split()[0],16) for l in subprocess.check_output([nm,'artifacts/usb-sram.elf'],text=True).splitlines() if len(l.split())==3}
u=Uc(UC_ARCH_ARM,UC_MODE_MCLASS|UC_MODE_THUMB)
u.mem_map(0x20000000,20480)
u.mem_write(0x20000000,Path('artifacts/usb-sram.bin').read_bytes())
buf=0x20003500
def call(name,a,b,c):
    for reg,val in zip([UC_ARM_REG_R0,UC_ARM_REG_R1,UC_ARM_REG_R2,UC_ARM_REG_SP,UC_ARM_REG_LR],[a,b,c,0x20004f00,0x20004001]):u.reg_write(reg,val)
    u.emu_start(symbols[name]|1,0x20004000,count=100000)
    return u.reg_read(UC_ARM_REG_R0)
def sector(n):
    assert call('ts_read',0,n,buf)
    return bytes(u.mem_read(buf,512))
assert sector(0)[510:]==b'\x55\xaa'
assert all(sector(i)==sector(i+17) for i in range(1,18))
assert sector(35)[64:75]==b'DATA    CSV'
assert sector(38).rstrip(b'\0')==Path('tests/fixtures/history.csv').read_bytes()
assert not call('ts_write',0,38,buf)
assert not call('ts_read',0,4133,buf)
assert sector(4132)==bytes(512)
print("PASS USB FAT16 boot, FAT copies, root, CSV, bounds and write rejection")
