# RoddaForth Nano v0.2

Run interactive Forth on a classic Arduino Nano (ATmega328P, 16 MHz) using just a USB data cable. The interpreter and compiler are written in AVR assembly. A paired Flash trampoline lets newly compiled RAM definitions call Flash words and other RAM definitions.

## Start a session

1. Install Arduino AVR Boards in Arduino IDE and check your Nano's COM port. Close Serial Monitor.
2. From this directory in a Windows PowerShell terminal run `./Upload.ps1 -Port COM7`, substituting your port. For the old bootloader add `-OldBootloader`. Uploading replaces the current sketch. The included HEX targets the classic Nano only.
3. Open Serial Monitor at **38400 baud** with **Newline**. Press reset to see the greeting. Send one line at a time.

```forth
UNUSED .
: SQUARE DUP * ;
12 SQUARE .
```

A fresh session reports 768 free bytes. The last line prints 144. Reset clears RAM definitions. Use EXPORT to display a definition for manual conversion into Flash source. This build has no SAVE word.

See [README.txt](README.txt) for the memory map, rebuild instructions and test limitations.
