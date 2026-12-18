# RoddaForth Nano changes

## v0.5 — AUTOSTART

- Run the newest saved AUTOSTART colon word on reset and return to the serial terminal if it finishes.
- Hold D2 low through reset to bypass startup for one session. The saved dictionary remains intact.
- Retain execution token addresses and the dictionary CRC seed from the supplied v0.4 build.
- The bootloader, 768-byte RAM dictionary and 12 KiB user Flash region are unchanged.

## v0.4 — Digital GPIO

- Add INPUT, OUTPUT, PULLUP, HIGH, LOW, TOGGLE, PIN@ and PIN! for D2–D13 and A0–A5.
- Reserve D0 and D1 for the serial terminal. Use CONSTANT to give a pin a name.

## v0.3 — Flash persistence

- Add SAVE-CHECK, SAVE and ERASE-FLASH with a callable boot service alongside Optiboot.

## v0.2 — USB serial

- Provide a 768-byte RAM dictionary and interactive Forth on a standard classic Nano bootloader.
