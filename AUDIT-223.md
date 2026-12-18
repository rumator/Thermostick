# ThermoStick 2.2.3 · LCD indicators

Development build. The ARM emulator decodes the LCD words for all four operating modes during startup and after six taps. It checks the shared diagonal, disabled alarms, delayed excursions, alarm recovery with and without acknowledgement, and restoration of the temperature display. The on-device page includes both Czech and English help.

The check and cross use COM3.0 with COM2.0 and COM1.0 respectively. PROFILE uses COM1.15. Physical verification of these segment assignments on the new firmware is pending. No new configuration keys, storage format or USB commands are required. The USB package preserves the existing bootloader.
