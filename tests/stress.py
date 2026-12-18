import tempfile
from core_arm import build,load
from pathlib import Path
from unicorn.arm_const import UC_ARM_REG_SP,UC_ARM_REG_R0,UC_ARM_REG_LR,UC_ARM_REG_PC
with tempfile.TemporaryDirectory() as d:
 elf=Path(d)/'stress.elf'
 build(['-DTS_FLASH','firmware/config.c','firmware/log.c','firmware/store.c','board/stress.c'],'stress',elf)
 u,entry=load(elf)
 for seed in range(1,4):
  u.reg_write(UC_ARM_REG_R0,seed)
  u.reg_write(UC_ARM_REG_SP,0x20004f00)
  u.reg_write(UC_ARM_REG_LR,0x0802fffd)
  u.emu_start(entry|1,0x0802fffc,timeout=90000000)
  assert u.reg_read(UC_ARM_REG_PC)==0x0802fffc,'emulation timed out'
  assert not u.reg_read(UC_ARM_REG_R0),('check failed',seed,u.reg_read(UC_ARM_REG_R0))
 print('PASS 6912 log rollover budgets, 6144 compact restarts, 288 restore budgets, 420 bit flips, sample and header salvage, incremental bounds vs full scans')
