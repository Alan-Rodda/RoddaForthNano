; Enter once after the serial greeting and normal Flash recovery.
; A dedicated termination thread returns directly to the terminal.
; Neither NEXT nor the execution tokens of v0.4 move.
AUTO_LOOKUP:
    ldi ZL,low(AUTO_NAME*2)
    ldi ZH,high(AUTO_NAME*2)
    ldi XL,low(token)
    ldi XH,high(token)
    ldi r16,9
    sts token_len,r16
AUTO_COPY:
    lpm r17,Z+
    st X+,r17
    dec r16
    brne AUTO_COPY
    st X,ZERO
    ldi r20,low(AUTO_FOUND)
    ldi r21,high(AUTO_FOUND)
    jmp FIND_FLASH_WORD
AUTO_FOUND:
    brcc AUTO_CHECK
    jmp MAIN
AUTO_CHECK:
    ; Accept a saved JMP DOCOL only. Ignore a same-name constant.
    cpi r25,high(FS_MIN/2)
    brlo AUTO_IGNORE
    cpi r25,high(FS_MAX/2)
    brsh AUTO_IGNORE
    movw ZL,r24
    lsl ZL
    rol ZH
    lpm r16,Z+
    cpi r16,0x0C
    brne AUTO_IGNORE
    lpm r16,Z+
    cpi r16,0x94
    brne AUTO_IGNORE
    lpm r16,Z+
    cpi r16,low(DOCOL)
    brne AUTO_IGNORE
    lpm r16,Z
    cpi r16,high(DOCOL)
    brne AUTO_IGNORE
    ; PD2 is an input at reset. Sample only if a startup word exists.
    cbi DDRD,2
    sbi PORTD,2
    ldi r16,low(8000)
    ldi r17,high(8000)
AUTO_SETTLE:
    subi r16,1
    sbci r17,0
    brne AUTO_SETTLE
    in r16,PIND
    cbi PORTD,2
    sbrs r16,2
    rjmp AUTO_BYPASS
    ldi r18,low(AUTO_THREAD*2)
    ldi r19,high(AUTO_THREAD*2)
    movw r2,r18
    clr INLINE_OFFSET
    movw ZL,r24
    ijmp
AUTO_THREAD:
    .dw MAIN
AUTO_IGNORE:
    jmp MAIN
AUTO_BYPASS:
    ldi ZL,low(AUTO_NOTICE*2)
    ldi ZH,high(AUTO_NOTICE*2)
    ldi r24,low(MAIN)
    ldi r25,high(MAIN)
    movw r0,r24
    jmp SERIAL_FLASH_CONT
AUTO_NAME:
    .db "AUTOSTART",0
AUTO_NOTICE:
    .db "AUTOSTART bypassed",13,10,0,0
; Compatibility word for this build only. The boot scanner uses the
; firmware CRC as its dictionary ABI key. Never retune this after moving XTs.
AUTO_ABI:
    .dw 0x1cc0
