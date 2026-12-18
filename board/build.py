from pathlib import Path
import shutil,subprocess
root=Path(__file__).resolve().parents[1]
gcc=Path(shutil.which("arm-none-eabi-gcc") or next(Path("C:/ST").glob("STM32CubeIDE*/STM32CubeIDE/plugins/*gnu-tools*/tools/bin/arm-none-eabi-gcc.exe")))
def tool(name):return gcc.with_name('arm-none-eabi-'+name+gcc.suffix)
import sys
sensor='--sensor' in sys.argv
if sensor:subprocess.run([sys.executable,'board/ntc.py'],cwd=root,check=True)
elf=root/'artifacts'/('sensor-sram.elf' if sensor else 'probe-sram.elf')
elf.parent.mkdir(exist_ok=True)
subprocess.run([gcc,'-Os','-mcpu=cortex-m0plus','-mthumb','-ffreestanding','-Wall','-Wextra','-Werror',
    '-nostdlib','-Ifirmware','-Tboard/probe.ld','board/probe.c',*(['-DSENSOR_TEST','board/sensor.c','firmware/log.c','firmware/store.c','-ffunction-sections','-fdata-sections','-Wl,--gc-sections'] if sensor else []),'firmware/display.c','-lc_nano','-lgcc','-o',elf],check=True,cwd=root)
subprocess.run([tool('size'),elf],check=True)
subprocess.run([tool('objcopy'),'-O','binary',elf,elf.with_suffix('.bin')],check=True)
