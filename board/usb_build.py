from pathlib import Path
import subprocess,shutil,struct,os
root=Path(__file__).resolve().parents[1]
os.chdir(root)
gcc=Path(shutil.which("arm-none-eabi-gcc") or next(Path("C:/ST").glob("STM32CubeIDE*/STM32CubeIDE/plugins/*gnu-tools*/tools/bin/arm-none-eabi-gcc.exe")))
def tool(n):return gcc.with_name("arm-none-eabi-"+n+gcc.suffix)
elf=Path('artifacts/usb-sram.elf')
elf.parent.mkdir(exist_ok=True)
import sys
subprocess.run([sys.executable,'board/ntc.py'],check=True)
data=Path('tests/fixtures/history.csv').read_bytes()
assert 0<len(data)<=512
Path('board/history.inc').write_text(','.join(map(str,data)))
subprocess.run([gcc,'-Os','-mcpu=cortex-m0plus','-mthumb','-ffreestanding','-Wall','-Wextra','-Werror','-ffunction-sections','-fdata-sections','-Wl,--gc-sections','-DTS_USB_PROBE','-nostdlib','-Ifirmware','-Tboard/probe.ld','board/usb.c','board/sensor.c','firmware/msc.c','firmware/store.c','-lc_nano','-lgcc','-o',elf],check=True)
subprocess.run([tool('size'),elf],check=True)
image=elf.with_suffix('.bin')
subprocess.run([tool('objcopy'),'-O','binary',elf,image],check=True)
b=image.read_bytes()
sp,pc=struct.unpack_from('<II',b)
assert sp==0x20004f00 and 0x20000000<pc<0x20000000+len(b) and pc&1 and len(b)<0x2800
