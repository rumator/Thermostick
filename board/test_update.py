from unicorn import Uc,UC_ARCH_ARM,UC_MODE_MCLASS,UC_MODE_THUMB,UC_HOOK_MEM_READ,UC_HOOK_MEM_WRITE
from unicorn.arm_const import UC_ARM_REG_PC,UC_ARM_REG_R0,UC_ARM_REG_R1,UC_ARM_REG_R2,UC_ARM_REG_LR,UC_ARM_REG_SP
from pathlib import Path
import struct,os,subprocess,shutil
os.chdir(Path(__file__).resolve().parents[1])
nm=shutil.which("arm-none-eabi-nm") or next(Path("C:/ST").glob("STM32CubeIDE*/STM32CubeIDE/plugins/*gnu-tools*/tools/bin/arm-none-eabi-nm.exe"))
symbols={l.split()[2]:int(l.split()[0],16) for l in subprocess.check_output([nm,'artifacts/updater.elf'],text=True).splitlines() if len(l.split())==3}
data=Path('artifacts/thermostick-222.bin').read_bytes()
fw=Path('artifacts/FIRMWARE.BIN').read_bytes()
u=Uc(UC_ARCH_ARM,UC_MODE_MCLASS|UC_MODE_THUMB)
for a,n in [(0x20000000,20480),(0x40022000,4096),(0x08000000,196608)]:u.mem_map(a,n)
u.mem_write(0x08000000,data)
def reset():u.mem_write(0x20000000,bytes(20480))
burst=[]
def flash(u,access,a,size,value,ctx):
 if access==16:u.mem_write(a,struct.pack('<I',8 if a==0x40022018 else 4))
 else:
  assert 0x08002800<=a<0x0800fb00
  if a<0x0800fa80 and (burst or value or a%128 or u.reg_read(UC_ARM_REG_PC)>=0x20000000):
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
def send(i,corrupt=None):
 buf=bytearray(fw[i*512:i*512+512])
 if corrupt is not None:buf[corrupt]^=1
 u.mem_write(0x20004000,bytes(buf))
 return call('receive_block',40+i,0x20004000)
assert call('valid')
for k in [0,4,8,12,16,20,24,28,32,415]:assert not send(0,k)
assert call('valid')
u.mem_write(0x08002800,bytes(48000))
assert send(0) and send(0) and not call('valid')
reset()
assert not call('valid')
for i in reversed(range(len(fw)//512)):assert send(i),i
assert call('valid')
assert bytes(u.mem_read(0x08000000,len(data)))==data
print('PASS invalid records, duplicate, interrupted update, reverse retry and full image CRC')
