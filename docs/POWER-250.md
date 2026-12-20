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

The meter displayed 11 to 40 microamps while running RC1. The board reported 110 low readings and no high readings, including when disconnected. One automatic attempt and a button wake were recorded. The operator needed the button.

## 2.5.0-rc2

RC2 briefly gates the USB clock and probes both data lines as inputs while the transceiver is off. A falling level opens an attach window. After 60 consecutive offline checks without a transition it opens a window for one RTC interval anyway. The push button remains available. USB bus activity returns the application to its normal connected state. An inactive port returns to power-down. The timer adds periodic load, so the RC1 readings do not establish RC2 average battery current.

Operation 14 retains the first six counters. High and low refer to D+. Words 6 and 7 (zero-based) report D- high readings and timed windows. The automatic counter tracks line transitions only.

Three trials on one physical board produced the following changes in the operation 14 counters.

| Trial | Offline checks | D+ high | D- high | Trigger for successful enumeration |
| --- | ---: | ---: | ---: | --- |
| First | 48 | 0 | 0 | Button |
| Short disconnect | 5 | 1 | 1 | Data line transition |
| Longer disconnect | 60 | 0 | 0 | Timed window |

All three remounts preserved 66 samples and the profile generation. The line transition alone was unreliable. A timed reattach was confirmed on this PC. Allow roughly a minute plus host enumeration time, or tap the button to request an immediate connection. The test did not determine average current across the full minute.

## 2.5.0-rc3

The mA recording showed two roughly five-second high-current intervals 69 seconds apart after startup. It does not establish their cause. RC3 removes the timer-based USB attachment attempt altogether. With a continuously powered board, a tap may be needed after plugging into a PC. Cold boot still starts USB immediately.

- NORMAL retains data-line detection. A falling line must follow two consecutive high probes on that line. If the disk stays absent, tap once.
- ECO does not probe data lines. Tap after connecting to wake USB from STOP.
- PERFORMANCE keeps its previous behavior. The sampling schedule, LCD heartbeat, settings format and loader images are unchanged.

The application uses binary search over the same 1,502 ADC thresholds as the SRAM test. At most 11 binary-search iterations replace up to 1,500 sequential steps. All 65,536 possible ADC input words were compared with the RC2 conversion including out-of-range values. For ADC raw 22408 (24.1 C), Unicorn counted 49,999 / 49,989 / 50,001 instructions in tick at simulated seconds 8–10 on RC2 and 6,034 / 6,024 / 6,036 on RC3. Those are emulator instruction counts only. Wall time and battery life remain unverified.

Read-only HID operation 14 reserves word 7 as zero. Word 0 counts offline checks including ECO. GPIO counters only advance in NORMAL. The ARM regression covers 185 consecutive low probes, a single false high, both data lines, manual fallback and ECO.

## 2.5.0-rc4

The board read both data lines low on all 100 RC3 checks in the observed session. RC4 removes GPIO probing. After five seconds of bus inactivity and entry to STOP, NORMAL presents USB every six offline seconds and ECO every 30. A short press can attach immediately. PERFORMANCE and cold boot retain direct USB startup.

During an attach attempt the RTC wakeup timer switches from the calendar second to 512 ticks of LSE/16 (nominally 250 ms). The firmware leaves calendar time and prescalers unchanged. RTC wake restores the normal timer on the next sleep. A USB wake edge or reset can start a short guard period. Only SOF or a transfer qualifies the host for the normal active hold. Computer enumeration takes additional time.

Read-only HID operation 14 now reports offline checks, timed-out windows, host responses, automatic attempts, button attempts, STOP returns, probe age and window flag in words 0 to 7. These counters diagnose events and cannot measure energy.

On one NORMAL-mode board, RC4 reported 36 offline checks, five timeouts, one host response, six automatic attempts, zero button attempts and 50 STOP returns. Windows mounted the disk. The profile, 66 samples and events matched the pre-update files byte for byte. ECO timing was checked in emulation only. Actual power draw has not been measured.

## RC5 power selector

Overview shows the saved power preference. Eco checks for a PC every 30 seconds, Normal every 6 seconds and Performance keeps USB awake. The preference persists across USB connections. The controller handles sleep and wake automatically within that preference. Enumeration takes additional time.

On the device page, a click requests a power-only settings commit. Operation 13 takes the expected profile generation, mode (0 Normal, 1 Eco, 2 Performance) and device tag at byte offsets 4, 8 and 12 as little-endian 32-bit words. A stale generation requires reopening the refreshed page. Changing power keeps the run and alarm state. Other pending edits stay in the form. Standalone previews without a connection only change the draft.

Operation 0 with word at offset 8 set to 1 requests extended telemetry. Response word 8 stores mode plus one in bits 8 to 15 and retains schedule options in the low byte. Zero in the mode field indicates legacy telemetry. Operation 13 returns the same extension.
