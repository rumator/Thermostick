from pathlib import Path
import subprocess,sys
root=Path(__file__).resolve().parents[1]
if not __debug__:sys.exit('Run with assertions enabled')
for target in ['build.py','tests/config_arm.py','tests/core_arm.py','board/build.py','tests/probe.py','tests/disk_arm.py','tests/inbox_arm.py','board/usb_build.py','board/test_usb.py','board/flash_build.py','board/test_flash.py','board/test_update.py','tests/stress.py']:
    subprocess.run([sys.executable,target],cwd=root,check=True)
print('All offline ARM checks passed.')
