; RoddaForth Nano v0.5
; AVRASM2 includes are assembled in the order below; do not reorder.
.include "00_config.inc"
.include "01_sram.inc"
.include "02_trampoline.inc"
.include "03_startup_serial_compiler.inc"
.include "04_threading_dictionary_helpers.inc"
.include "05_flash_primitives.inc"
.include "07_export.inc"
.include "06_flash_colon_definitions.inc"
.include "11_autostart.inc"
FS_IMAGE_END:
.if (PC > 0x2400)
.error "Firmware overlaps user Flash"
.endif
