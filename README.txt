RoddaForth Nano v0.2 | Classic Nano, ATmega328P, 16 MHz only
Based on RoddaForthRF MCU328P v0.1a with the v0.1b control fix.
No radio, servo, OLED or buttons. Leave D0 and D1 free.

Uploading replaces the existing sketch. Use the USB bootloader.
Install Arduino AVR Boards in Arduino IDE. Close Serial Monitor.
Extract the ZIP and open PowerShell in the folder containing Upload.ps1.
Use your Nano's COM port in place of COM5.
  .\Upload.ps1 -Port COM5
For an older Nano bootloader use
  .\Upload.ps1 -Port COM5 -OldBootloader
The script uses the default Windows Arduino15 location and avrdude verification.
If using a different uploader select the supplied HEX and the correct Nano bootloader.

Open Arduino IDE Serial Monitor at 38400 baud, Newline. Press reset if needed.
Send one line at a time and wait for ok. CR, LF and CRLF are accepted.
  UNUSED .             expect 768 on fresh reset
  21 DOUBLE .          expect 42 from Flash
  : SQ DUP * ;
  12 SQ .              expect 144 from RAM
  .S                   expect <0>
A multiline definition suppresses ok until the terminating semicolon.
Serial I/O is polled. Avoid sending commands during execution or delays.
Reset (including possible auto-reset on opening the port) loses RAM words.
EXPORT text can be viewed but Serial Monitor does not generate include files.

To rebuild, create a Microchip Studio AVR Assembler project for ATmega328P.
Replace the generated main.asm with this one. Put all .inc files beside it.
Build main.asm only. To upload a rebuild replace RoddaForthNano.hex with its HEX.
The supplied image was assembled with AVRA after expanding AVRASM2 string
macros, with eight zero-padding warnings. Simulation used AVR8js and mocked
UART registers. Physical serial timing, Windows script and Studio build untested.

v0.2 SRAM layout (hex)
0100-01FF terminal input
0200-02FF interpreter and compiler variables, with spare space
0300-03FF data stack
0400-04FF Forth return stack
0500-07FF dictionary (768 bytes, HERE starts at decimal 1280)
0800-08FF AVR hardware stack, SP starts at RAMEND
No EEPROM SAVE. Recheck any hard-coded SRAM addresses before reuse.
