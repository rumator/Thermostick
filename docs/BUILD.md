# Build and test

End users need only the [installation guide](INSTALL.md). These instructions are for rebuilding or modifying the firmware.

## Reference environment

Verified on Windows with Python 3.13, Node.js 24, Arm GNU Toolchain 13.3.1 from STM32CubeIDE, and Chrome. The toolchain needs newlib-nano, binutils and nosys specs. Put arm-none-eabi-gcc and its companion tools on PATH. The scripts also search the default C:/ST STM32CubeIDE tree. Run commands from the repository root with Python assertions enabled.

```powershell
python -m venv .venv
.\.venv\Scripts\Activate.ps1
python -m pip install -r requirements-dev.txt
pnpm install --frozen-lockfile
python build.py
python board/flash_build.py
python tools/release.py
```

CI uses pnpm 10.24.0 with the frozen lockfile for Terser 5.44.1. Install dependencies before running either build script. The first build generates the C configuration tables and standalone demo from src/schema.js. The second builds the packed page, bootloader, application, manifest and USB package. The last checks the images against the published hashes. A different toolchain can change binary layout or exceed the flash limit. Investigate before updating reference files.

## Regression checks

```powershell
python tests/run.py
python tools/release.py
$chrome = "C:/Program Files/Google/Chrome/Application/chrome.exe"
python tests/browser.py $chrome
python board/test_update.py $chrome
python board/test_snapshot.py $chrome artifacts/snapshot.htm
python board/test_live.py $chrome artifacts/snapshot.htm
python board/test_panel.py $chrome artifacts/snapshot.htm
```

The ARM suite builds its own simulated disk and synthetic data before the browser tests. It exercises boot, ADC, LCD, clock recovery, FAT writes, interrupted updates, corruption and power cuts. Browser tests use local pages and mock HID. None of these commands programs a physical device.

For an intentional release, review the version strings, paths and linker limits. Run `python tools/release.py --write` to regenerate the factory HEX, migration HEX and SHA256SUMS from the reviewed image. Then repeat verification. The application in 2.4.4 uses 56,287 of 67,584 bytes across the code and web sections. They have separate linker limits of 39,552 and 28,032 bytes. Check size after every UI edit.

## Hardware checks

Use a test unit. Verify operation on USB and battery separately. Compare the live clock with UTC, stop and resume recording, refresh the snapshot and check that old samples survived. Run the updater interruption tests in emulation before trying a new package. The optional board/webhid_check.py opens an interactive browser and can synchronize the device clock.
