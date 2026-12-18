# RoddaForth Nano v0.5 • AUTOSTART

Classic Nano, ATmega328P at 16 MHz. This build runs a saved colon definition named AUTOSTART after the serial greeting. It needs no PC once programmed. No startup word means normal terminal operation. A constant named AUTOSTART is ignored.

**Using a standard Nano bootloader?** [Download v0.2](https://github.com/Alan-Rodda/RoddaForthNano/archive/00a97a35d759de964a862072f3e96cc91e0b70d6.zip) to start using Forth over USB without an ISP programmer. That version keeps new words in RAM until reset. For persistent words, install v0.5 using the [ISP installation instructions](#first-installation-with-microchip-studio-and-avrisp-mkii).

## Upgrade from v0.3 or v0.4

Back up your Forth source. If you already saved a word named AUTOSTART, it will run on the first boot. Disconnect external loads for the first test. Close Serial Monitor, extract the ZIP to a new directory and use a normal PowerShell terminal there.

    .\Upload.ps1 -Port COM7

Substitute your port. Use the application upload only. The ISP image would erase the user dictionary. No bootloader, fuse or lock changes are needed for v0.3 or v0.4 boards. Select 38400 baud and Newline. Expect RoddaForth Nano v0.5 USB serial.

The supplied v0.4 HEX and this build share their dictionary ABI. Execution token addresses, CRC seed 0xBC04 and page layout match. A v0.4 page was tested in simulation. Custom builds and v0.3 saves do not have this guarantee. On a physical Nano, a FLASH10 definition saved under v0.4 ran automatically after the v0.5 USB upgrade. Holding D2 low restored terminal access. The endless-loop and empty-replacement cases were tested in simulation.

## First startup test

Send each line separately, waiting for ok. Use a fresh RAM dictionary because SAVE commits every eligible RAM word.

    : AUTOSTART ." READY" CR ;
    SAVE .

Expect -1. Reset and check for READY after the greeting. Test the terminal with 21 DOUBLE . and expect 42. A returning definition leaves its stack results intact. Use balanced startup words. Running AUTOSTART by name at the prompt also works.

## Recovery and disabling automatic execution

Test recovery before installing an endless loop. With power removed, connect D2 to GND through a 1 kOhm resistor. Disconnect any other device driving D2. Apply power or reset with D2 low. Keep it low through Serial Monitor opening, which may reset the board. Expect AUTOSTART bypassed. Remove the connection once the message appears. This skips one startup and keeps the complete Flash dictionary.

D2 is sampled as an input with a temporary pull-up for about 2 ms only when a startup colon word exists. The pull-up is then cleared. An attached peripheral holding D2 low will also inhibit startup.

To stop automatic work persistently, bypass startup and save an empty replacement. It shadows the older definition and occupies a new Flash page. It does not reclaim older pages.

    : AUTOSTART ;
    SAVE .

To erase **all** user definitions, bypass startup, start with an empty RAM dictionary and use ERASE-FLASH . instead. This also removes AUTOSTART.

## Standalone LED example

After testing recovery, send these lines. If you have already saved FLASH10, you can instead use a single returning definition such as : AUTOSTART FLASH10 ; followed by SAVE .

    : AUTOSTART 13 OUTPUT BEGIN 13 TOGGLE 500 MS AGAIN ;
    SAVE .

Reset without the D2 connection. The onboard LED should change state every half second. The terminal is unavailable during an infinite loop. Use the D2 recovery procedure above. Resetting over USB can also trigger startup.

## Digital pins

D2–D13 are 2–13. A0–A5 are 14–19. D0 and D1 are reserved for the terminal. A6 and A7 are analogue-only. These words reject invalid pins and stack underflow without changing the port or consuming arguments. Existing raw memory words do not enforce these restrictions.

| Word | Stack effect | Action |
|---|---|---|
| INPUT | ( pin -- ) | Input, pull-up off |
| OUTPUT | ( pin -- ) | Enable output, retaining the current output latch |
| PULLUP | ( pin -- ) | Input, internal pull-up on |
| HIGH | ( pin -- ) | Set latch |
| LOW | ( pin -- ) | Clear latch |
| TOGGLE | ( pin -- ) | Invert latch |
| PIN! | ( value pin -- ) | Clear for zero, set for any other 16-bit value |
| PIN@ | ( pin -- flag ) | Sample digital input, high = -1 and low = 0 |

HIGH, LOW, TOGGLE and PIN! affect the pull-up when the pin is an input. Set the latch before OUTPUT if the initial level matters. Changes to one pin preserve the others on its port. Reset restores hardware defaults. SAVE persists definitions, not live pin states.

### Onboard LED

Send one line at a time and wait for ok. The pin name uses the built-in CONSTANT word.

    13 CONSTANT LED
    LED LOW LED OUTPUT
    LED HIGH
    LED TOGGLE
    LED PIN@ .
    : BLINK LED HIGH 250 MS LED LOW 250 MS ;
    : FLASH10 LED LOW LED OUTPUT 10 0 DO BLINK LOOP ;
    FLASH10

FLASH10 takes about five seconds. MS uses the same blocking delay primitive in RAM and Flash definitions. Dispatch and loop overhead also contribute to elapsed time. To save this example on a v0.3-equipped Nano, send SAVE . and expect -1. After reset send FLASH10 again. For the next example reuse LED or define it first.

### Active-low button

Connect a normally open pushbutton between D2 and GND. Keep D2 configured as an input.

    2 CONSTANT BUTTON
    : SETUP LED LOW LED OUTPUT BUTTON PULLUP ;
    : CHECK BUTTON PIN@ 0= LED PIN! ;
    SETUP
    CHECK

CHECK samples once. Run it with the button released, then again while pressed. The LED should light when pressed. Run SETUP after each reset before CHECK.



## First installation with Microchip Studio and AVRISP mkII

1. Close the Arduino IDE serial monitor. Remove all loopback jumpers. Power the Nano via USB and connect the AVRISP mkII to ICSP with pin 1 aligned. The programmer senses target voltage. In Tools > Device Programming choose AVRISP mkII, ATmega328P and ISP. Apply and read the signature. Proceed only for 0x1E950F.
2. Before erasing anything, read Flash and EEPROM into separate backup files, and record fuse and lock bytes. Verify that you have usable backups. If the chip is read-protected or the signature differs, stop. The first installation replaces the existing application and bootloader. An ISP chip erase also erases EEPROM unless EESAVE is programmed. Back up any data you care about even if EESAVE is programmed.
3. Check BOOTRST is programmed and BOOTSZ[1:0] = 01 (1024 words, start word 0x3C00). The classic Nano high fuse 0xDA already selects this layout. High fuse 0xD2 has the same boot settings with EESAVE programmed. If the board has other settings, review them before proceeding. Preserve SPIEN, RESET and clock settings. Do not blindly copy fuse values from another board.
4. In Memories > Flash select **ISP/Nano05-ISP-ONLY.hex**. Use chip erase, program and verify. This single image contains the Forth application, the boot service and Optiboot. Leave the EEPROM file field empty. Restore the EEPROM backup if chip erase removed data you need. No EEPROM is required by the firmware.
5. After verifying Flash, set the six implemented lock bits to 0x2F (some tools show 0xEF with unused bits set). BLB12:BLB11 = 10 prevents boot-section writes while allowing the interpreter to read its service signature. BLB02:BLB01 = 11 allows the service to write application Flash. LB2:LB1 = 11. Check the named fields before applying. The usual Arduino 0x0F blocks the signature read. A chip erase is needed to release an already programmed lock bit.
6. Disconnect the programmer with power removed, reconnect USB and open Arduino Serial Monitor at 38400 baud, Newline. Press reset. Expect RoddaForth Nano v0.5 USB serial. Initial output may take a moment while Flash is checked.

## First test

Send one line at a time and wait for ok. Use a fresh reset with no other definitions.

    : DOUBLE-IT 2 * ;
    : QUADRUPLE DOUBLE-IT DOUBLE-IT ;
    SAVE-CHECK .S
    . . . .
    SAVE .
    UNUSED .
    10 QUADRUPLE .

Expect <4> 2 128 30592 -1 on a blank user dictionary. The four dots consume the four check values. SAVE prints -1, UNUSED prints 768, and QUADRUPLE prints 40. Disconnect and reconnect USB, then try 10 QUADRUPLE . again. Expect 40. Check SEE QUADRUPLE as well.

## Commands

- SAVE-CHECK ( -- count bytes address flag ) performs a dry run. Bytes includes page padding and the six-byte trailer. Address is a Flash byte address. Four zeroes indicate a failed check.
- SAVE ( -- flag ) converts the entire current RAM dictionary. It writes only the new batch, checks each page, rescans the Flash chain, then releases RAM on success. A failed check or verify returns 0 with RAM retained. A successful operation returns -1. Re-enter definitions after a failed eligibility check if needed. Reset discards unsaved RAM.
- ERASE-FLASH ( -- flag ) permanently removes ALL user Flash definitions. Use only at the prompt with an empty RAM dictionary. Firmware, bootloader and EEPROM are outside the erase range. Never interrupt an erase. Reset before trying it if there are unsaved words you intend to discard.

Use these three commands directly at the prompt. Keep power stable until the result. Avoid sending more lines while programming. The service is intended for occasional saves, not a logging loop.

Supported inputs include colon definitions, constants, prior RAM or saved words, IF/ELSE, counted loops, BEGIN loops, numeric literals and dot-quote text. VARIABLE, CREATE, S-quote strings and arbitrary data layouts are unsupported. A reference to a mutable RAM definition prevents saving the batch. Numeric literals are preserved verbatim, so do not embed temporary RAM addresses. Use only normal compiler-generated definitions, never hand-edited code fields or raw threaded data. CRC detects accidental damage and does not validate arbitrary machine code.

## Later USB uploads and recovery

For later application-only updates use a normal Windows PowerShell terminal in this directory with the monitor closed. Substitute the actual port.

    .\Upload.ps1 -Port COM7

This uses the root RoddaForthNano.hex through Optiboot at 115200. Never upload the ISP image over serial. A sketch or firmware upload can overwrite the user region. A changed firmware checksum can hide old definitions because their XTs may have moved. Keep your Forth sources on the PC before updates. If the new firmware rejects older definitions, re-enter and save them from your source. Burning the standard Arduino bootloader replaces this service.

For recovery use the AVRISP mkII to restore your original Flash backup, EEPROM if necessary, and original fuse and lock settings, setting locks last. If SAVE-CHECK gives zeroes on the two-word example, verify the combined image and boot lock settings before retrying.

## Implementation

Byte ranges are 0x0000–0x47FF for the engine, 0x4800–0x77FF for 96 user pages of 128 bytes, 0x7800–0x7DFF for the reset jump and page service, and 0x7E00–0x7FFF for Arduino Optiboot. SRAM retains 768 bytes of dictionary and 256 bytes each for the data, return and AVR hardware stacks. The page buffer occupies 0x0280–0x02FF. The firmware polls EEPROM busy status only, without reading or writing any EEPROM cells.

The newest batch starts below the previous one. Each native header links to its predecessor. Each RAM header's extra two-byte XT and two-byte code field become a four-byte JMP. This preserves body offsets. Calls use relocated Flash word addresses and branches use Flash byte addresses. Each batch ends with a six-byte trailer containing the starting byte address, newest header word address and chained CRC16. Reset scans from the highest batch down until a missing or invalid record. An interrupted save can lose the newest batch. This is not a transactional guarantee. A corrupt older batch hides all later batches.

## Build and tests

Build main.asm and boot/gate.asm as separate ATmega328P AVR Assembler projects. Keep the .inc files beside main.asm. Use the resulting application and gate HEX in the paths shown by Combine.py and run python Combine.py to regenerate the ISP image. The supplied builds use AVRA 1.4.2 with the two AVRASM2 string macros expanded before assembly. Eight padding warnings occur in existing string data. See tests/README.txt for reproduction.

ArduinoCore-avr 1.8.8 Optiboot is included unchanged as a separate program. Its corresponding upstream sources, build files and GPL v2 text are in boot/source and boot/COPYING. Source https://github.com/arduino/ArduinoCore-avr/tree/1.8.8/bootloaders/optiboot
ATmega328P datasheet https://docs.arduino.cc/resources/datasheets/ATmega328P-datasheet.pdf
