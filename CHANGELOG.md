# Changelog

## 2.2.3 · Development

- Display the current operating mode with PROFILE on startup, configuration changes and six taps.
- Show a check for normal samples, a flashing cross during the alarm delay and a steady cross for active or latched alarms.
- [LCD reference](FLASH-223.md#lcd-reference) · [Verification](AUDIT-223.md)

## 2.2.2

- Seed a lost RTC from the Windows system directory creation time with the configured UTC offset.
- Check time on a verified browser HID connection. Correct missing UTC or drift over five seconds when safe for recorded history.
- Explain the LCD symbols, temporary messages and errors 9901–9906 in Czech and English.
- Add Windows directory fixtures and browser clock regression tests.

[Verification](AUDIT-222.md) · [User guide](FLASH-222.md)

## Earlier versions

- [2.2.1](docs/history/FLASH-221.md) · [Audit](docs/history/AUDIT-221.md)
- [2.2](docs/history/FLASH-22.md) · [Audit](docs/history/AUDIT-22.md)
- [2.0](docs/history/FLASH-20.md) · USB updater, WebHID and compression
- [1.1](docs/history/FLASH-11.md) · [1.0](docs/history/FLASH-10.md)
- [0.6](docs/history/FLASH-06.md) · [0.5](docs/history/FLASH-05.md) · [0.4](docs/history/FLASH-04.md) · [0.3](docs/history/FLASH-03.md)

[Early development](docs/history/DEVELOPMENT.md) · [Bench notes](docs/history/BOARD-TEST.md)
