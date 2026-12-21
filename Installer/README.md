# RoddaForth Nano v0.5 Windows ISP installer

[Download the hardware-tested ZIP](./RoddaForthNano-v0.5-ISP-Installer.zip?raw=true) and extract it. Follow README.txt inside. Use the bundled firmware, which predates the later optimisations on main. The installer verifies the exact image before programming.

Classic 5 V, 16 MHz ATmega328P Nano only. Connect the AVRISP mkII to ICSP with power off, align pin 1, then power the Nano by USB. Close other programming software.

Run `.\Install-RoddaForthNano.ps1 -Check` in PowerShell for a read-only backup. Keep the first backup. Installation replaces the sketch, bootloader and saved Flash dictionary.

On 21 December 2026 a Nano running Blink passed installation, Flash and EEPROM verification, SAVE across power loss, AUTOSTART and D2 bypass. The lock byte changed from 0xFF to 0xEF. Fuses FF/DA/FD were already correct. This test did not exercise fuse changes or nonblank EEPROM restoration.

ZIP SHA-256 `02482341ffd8dda50a6635e7488704b32e6a32c95078ddae5fd3823c7a9d0d20`
