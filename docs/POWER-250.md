# ThermoStick 2.5.0-diag2 power measurements

Single board, external 3.4 V supply at the battery contacts, cell removed, USB disconnected. The operator read a Parkside PDM 300 C3 on the DC mA range. These are displayed readings, not integrated averages. Each phase ran for 20 RTC ticks. The LCD displayed a fixed phase number throughout each phase.

| Phase | Cumulative changes | Indicated current | WFE returns |
| --- | --- | ---: | ---: |
| 0001 | Baseline STOP, sensor sampled each second | 0.7 mA | 20 |
| 0002 | Low-power regulator in STOP | 0.7 mA | 20 |
| 0003 | Skip sensor conversions | 0.7 mA | 20 |
| 0004 | Hold USB controller in reset and disconnect D+ pull-up | 0.09 mA | 20 |
| 0005 | Also power down USB transceiver | 0.02 mA | 21 |

After reconnecting, diagnostic operation 14 reported 100 ticks, phase 0 and armed flag 0. The device returned to live temperature with 66 stored samples. Wake counts track returns from WFE, not time spent asleep.

The largest drop coincided with two changes in phase 4. Their individual contributions are unknown. The last reading is only two display counts on the selected range. A battery runtime estimate needs an average measured with temperature sampling, LCD updates and USB attachment detection enabled. The diagnostic restores USB on timeout before reconnection, so this run does not demonstrate automatic host detection while the transceiver is off.

## 2.5.0-rc1

Normal and ECO profiles power down the USB transceiver after five seconds of bus inactivity when STOP is allowed. Performance retains the previous behavior. The RTC wakes the MCU each second. Sensor sampling follows the configured profile. No diagnostic phase replaces real measurements.

With USB held in reset and powered down, the firmware briefly samples PA12 as an input with a weak pull-up, then restores its GPIO settings. Low suggests a host pull-down and triggers USB reattachment. A stuck low input limits repeated attempts to about once every two minutes. A debounced button press also restores the USB interface. This is a data-line heuristic, not a VBUS measurement.

For bench diagnostics, read-only HID operation 14 returns six little-endian uint32 counters starting at byte 4. In order they count offline probes, high readings, low readings, automatic reattachments, button reattachments and returns from WFE. Reattachments count attempts. Verify successful enumeration separately. All counters reset at startup.
