# ThermoStick 2.2.2 verification

The Windows FAT16 directory creation time initializes a relative clock once per mount. The system directory is identified by its short alias, hidden/system/directory attributes, creation fields and a nonzero cluster. This is an estimate from a trusted host. FAT supplies no UTC offset. Devices with valid UTC ignore the hint. WebHID checks the device tag before any clock write.

The ARM emulator exercised a Windows root entry captured on this PC, malformed dates, ignored files, repeated writes, battery loss, leap dates, USB updates and log recovery. Offline Chrome tests covered both guides, the 5 s tolerance, relative time, low voltage, storage errors and device mismatch. The 2.2.1 and 2.2.2 bootloader regions match.

On ThermoStick_01 the USB update retained the previous 624 samples. Windows created the system directory. Four read-only HID checks found UTC within one second of the host before any browser time write. Auto-start recorded 22 additional samples before pause was restored. Other Windows policies, offsets and battery-only operation were not tested on hardware.
