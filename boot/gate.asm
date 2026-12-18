; ATmega328P, BOOTRST programmed, BOOTSZ=01 (1024 words)
.include "m328pdef.inc"
.cseg
.org 0x3C00
    jmp 0x3F00              ; unmodified Arduino Optiboot at byte 0x7E00
    .db "RF03"
; CALL 0x3C04. Z=page BYTE address. r16=0 erase, 1 replace.
; X points to 128-byte SRAM source. No interrupts while RWW is disabled.
; Clobbers Z, X, r0:r1, r16:r17. C set on invalid request.
PAGE_GATE:
    cpi ZH, 0x48
    brlo REJECT
    cpi ZH, 0x78
    brsh REJECT
    mov r17,ZL
    andi r17,127
    brne REJECT
    cpi r16,2
    brsh REJECT
    in r17,SREG
    push r17
    cli
EEP_IDLE:
    sbic EECR, EEPE
    rjmp EEP_IDLE
    rcall READY
    ldi r17,3
    out SPMCSR,r17
    spm
    rcall READY
    tst r16
    breq REENABLE
    ldi r16,64
    ldi r17,1
FILL_PAGE:
    ld r0,X+
    ld r1,X+
    out SPMCSR,r17
    spm
    adiw ZL,2
    dec r16
    brne FILL_PAGE
    subi ZL,128
    sbci ZH,0
    ldi r17,5
    out SPMCSR,r17
    spm
    rcall READY
REENABLE:
    ldi r17,17
    out SPMCSR,r17
    spm
    rcall READY
    clr r1
    pop r17
    out SREG,r17
    clc
    ret
READY:
    in r17,SPMCSR
    sbrc r17,SPMEN
    rjmp READY
    ret
REJECT:
    sec
    ret
