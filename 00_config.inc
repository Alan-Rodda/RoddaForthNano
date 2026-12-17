; Classic Nano 16 MHz
.include "m328pdef.inc"

; v0.8b feature switches (1=enabled, 0=disabled).
; Defaults reproduce v0.8, with no intended change to emitted Flash bytes.
.equ ENABLE_SEE = 1
.equ ENABLE_FLASH_TESTS = 0

; 768-byte unified RAM dictionary, mirrored into Flash word addresses.
.equ RAM_DICT_SIZE = 768
.equ RAM_DICT_BASE = 0x0500
.equ RAM_DICT_END = RAM_DICT_BASE + RAM_DICT_SIZE
.equ RAM_DICT_LAST_PAGE = high(RAM_DICT_END - 1)


.def temp   = r16
.def count  = r17
.def flags  = r18
.def regnum = r20
.def value  = r21
.def ticks  = r22
.def char   = r23
.def FRP_L  = r4
.def FRP_H  = r5
.def INLINE_OFFSET = r6 ; transient inline-reader selector: 0 Flash, 1 RAM
.def ZERO = r7 ; permanent zero, initialised at RESET; never write elsewhere

 ; MakeDef "NAME" - linked Flash header, no explicit word labels.
; Link and PC are Flash WORD addresses in AVRASM2 .cseg.
.set Link = 0
.macro MakeDef
    .set CurrentDef = PC
    .dw Link
    .if (STRLEN(@0) & 1) == 0
        .db STRLEN(@0), @0, 0
    .else
        .db STRLEN(@0), @0
    .endif
    .set Link = CurrentDef
.endmacro

; Standalone name metadata for internal runtime routines.
; Layout in Flash byte order: optional pad, magic (2), name, length, code.
; The final length byte is immediately before the routine's word-aligned XT.
; This does NOT add a dictionary link or any runtime jump.
.macro RuntimeName
    .if (STRLEN(@0) & 1) == 0
        ; One .db directive: AVRASM2 pads each .db in .cseg to a full word.
        ; Splitting the pad into a separate .db would leave a zero byte
        ; immediately before the XT instead of the name length.
        .db 0, 0xA5, 0x5A, @0, STRLEN(@0)
    .else
        .db 0xA5, 0x5A, @0, STRLEN(@0)
    .endif
.endmacro

