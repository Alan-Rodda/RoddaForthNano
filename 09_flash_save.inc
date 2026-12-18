; Flash persistence. Byte addresses except linked headers and XTs (words).
; Each batch grows down by whole 128-byte pages. Native definitions in RAM
; order, FF padding, then start, newest header (word), CRC16 at top-6.
; CRC seeded by firmware and chained through earlier batches.
.equ FS_MIN = 0x4800
.equ FS_MAX = 0x7800
.equ FS_GATE = 0x3C04

FS_CRC:                      ; r16 input, r8:r9 accumulator
    eor r8,r16
    ldi r17,8
FS_BIT:
    lsr r9
    ror r8
    brcc FS_BIT_END
    ldi r16,1
    eor r8,r16
    ldi r16,0xA0
    eor r9,r16
FS_BIT_END:
    dec r17
    brne FS_BIT
    ret

FS_BOOT:
    ldi r16,low(FLASH_LAST_HEADER)
    sts fs_latest,r16
    ldi r16,high(FLASH_LAST_HEADER)
    sts fs_latest+1,r16
    ser r16
    mov r8,r16
    mov r9,r16
    ldi ZL,low(RESET*2)
    ldi ZH,high(RESET*2)
FS_FIRMWARE:
    lpm r16,Z+
    rcall FS_CRC
    ldi r17,high(FS_IMAGE_END*2)
    cpi ZL,low(FS_IMAGE_END*2)
    cpc ZH,r17
    brne FS_FIRMWARE
    ldi r24,low(FS_MAX)
    ldi r25,high(FS_MAX)
FS_SCAN:
    sts fs_top,r24
    sts fs_top+1,r25
    sts fs_seed,r8
    sts fs_seed+1,r9
    cpi r25,high(FS_MIN)
    brne FS_READ_BATCH
    tst r24
    breq FS_STOP
FS_READ_BATCH:
    movw ZL,r24
    sbiw ZL,6
    lpm r18,Z+
    lpm r19,Z+
    lpm r20,Z+
    lpm r21,Z+
    cpi r19,high(FS_MIN)
    brlo FS_STOP
    cp r18,r24
    cpc r19,r25
    brsh FS_STOP
    mov r16,r18
    andi r16,127
    brne FS_STOP
    movw r22,r20
    lsl r22
    rol r23
    brcs FS_STOP
    cp r22,r18
    cpc r23,r19
    brlo FS_STOP
    sbiw r24,2
    cp r22,r24
    cpc r23,r25
    brsh FS_STOP
    movw ZL,r18
FS_SCAN_CRC:
    lpm r16,Z+
    rcall FS_CRC
    cp ZL,r24
    cpc ZH,r25
    brne FS_SCAN_CRC
    lpm r16,Z+
    lpm r17,Z
    cp r8,r16
    cpc r9,r17
    brne FS_STOP
    sts fs_latest,r20
    sts fs_latest+1,r21
    movw r24,r18
    rjmp FS_SCAN
FS_STOP:
    ret

; Only direct interpreter calls can modify Flash. No active RAM thread
; or saved Flash caller may be discarded by these operations.
FS_ALLOWED:
    movw r24,r2
    cpi r24,low(INTERPRETER_THREAD*2)
    brne FS_NO
    cpi r25,high(INTERPRETER_THREAD*2)
    brne FS_NO
    tst FRP_L
    brne FS_NO
    lds r16,compile_mode
    tst r16
    brne FS_NO
    ldi ZL,4
    ldi ZH,0x78
    lpm r16,Z+
    cpi r16,'R'
    brne FS_NO
    lpm r16,Z+
    cpi r16,'F'
    brne FS_NO
    lpm r16,Z+
    cpi r16,'0'
    brne FS_NO
    lpm r16,Z
    cpi r16,'3'
    brne FS_NO
    clc
    ret
FS_NO:
    sec
    ret

MakeDef "ERASE-FLASH"
XT_FS_ERASE:
    cpi YH,high(data_stack+256)
    brlo FS_ERASE_OK
    jmp WORD_OVERFLOW_NEXT
FS_ERASE_OK:
    ; Refuse to strand live RAM words that call saved definitions.
    lds r16,ram_thread_here
    lds r17,ram_thread_here+1
    cpi r16,low(RAM_DICT_BASE)
    brne FS_FALSE
    cpi r17,high(RAM_DICT_BASE)
    brne FS_FALSE
    rcall FS_ALLOWED
    brcs FS_FALSE
    ldi r18,low(FS_MAX)
    ldi r19,high(FS_MAX)
FS_ERASE_PAGE:
    subi r18,128
    sbci r19,0
    movw ZL,r18
    ldi r17,128
FS_BLANK:
    lpm r16,Z+
    cpi r16,255
    brne FS_DO_ERASE
    dec r17
    brne FS_BLANK
    rjmp FS_ERASE_NEXT
FS_DO_ERASE:
    movw ZL,r18
    clr r16
    call FS_GATE
    brcs FS_ERASE_BAD
    movw ZL,r18
    ldi r17,128
FS_ERASE_VERIFY:
    lpm r16,Z+
    cpi r16,255
    brne FS_ERASE_BAD
    dec r17
    brne FS_ERASE_VERIFY
FS_ERASE_NEXT:
    cpi r19,high(FS_MIN)
    brne FS_ERASE_PAGE
    tst r18
    brne FS_ERASE_PAGE
    rcall FS_BOOT
    rjmp FS_TRUE
FS_ERASE_BAD:
    rcall FS_BOOT
FS_FALSE:
    clr r24
    clr r25
    jmp PUSH_CELL_NEXT
FS_TRUE:
    ser r24
    ser r25
    jmp PUSH_CELL_NEXT

MakeDef "SAVE-CHECK"
XT_FS_CHECK:
    cpi YH,high(data_stack+256)
    brsh FS_STACK_FULL
    cpi YL,249
    brsh FS_STACK_FULL
    clr r16
    rcall FS_PASS
    brcs FS_CHECK_FAIL
    lds r16,fs_count
    st Y+,r16
    st Y+,ZERO
    lds r18,fs_start
    lds r19,fs_start+1
    lds r20,fs_top
    lds r21,fs_top+1
    sub r20,r18
    sbc r21,r19
    st Y+,r20
    st Y+,r21
    st Y+,r18
    st Y+,r19
    rjmp FS_TRUE
FS_CHECK_FAIL:
    ldi r16,6
FS_CHECK_ZERO:
    st Y+,ZERO
    dec r16
    brne FS_CHECK_ZERO
    rjmp FS_FALSE
FS_STACK_FULL:
    jmp WORD_OVERFLOW_NEXT

MakeDef "SAVE"
XT_FS_SAVE:
    cpi YH,high(data_stack+256)
    brsh FS_STACK_FULL
    clr r16
    rcall FS_PASS
    brcs FS_FALSE
    ldi r16,1
    rcall FS_PASS
    brcs FS_FALSE
    rcall FS_BOOT
    lds r16,fs_top
    lds r17,fs_top+1
    lds r18,fs_start
    lds r19,fs_start+1
    cp r16,r18
    cpc r17,r19
    breq FS_COMMITTED
    rjmp FS_FALSE
FS_COMMITTED:
    sts ram_latest,ZERO
    sts ram_latest+1,ZERO
    ldi r16,low(RAM_DICT_BASE)
    ldi r17,high(RAM_DICT_BASE)
    sts ram_here,r16
    sts ram_here+1,r17
    sts ram_thread_here,r16
    sts ram_thread_here+1,r17
    rjmp FS_TRUE

; Pass 0 fully validates and lays out the batch before pass 1 writes.
; Save entry SP for unwinding nested validation and verification errors.
FS_PASS:
    sts fs_mode,r16
    in r16,SPL
    sts fs_sp,r16
    in r16,SPH
    sts fs_sp+1,r16
    rcall FS_ALLOWED
    brcs FS_ABORT
    lds r18,ram_latest
    lds r19,ram_latest+1
    mov r16,r18
    or r16,r19
    breq FS_ABORT
    lds r20,ram_thread_here
    lds r21,ram_thread_here+1
    sbrc r20,0
    rjmp FS_ABORT
    ldi r16,low(RAM_DICT_END)
    ldi r17,high(RAM_DICT_END)
    cp r16,r20
    cpc r17,r21
    brlo FS_ABORT
    cp r18,r20
    cpc r19,r21
    brsh FS_ABORT
    cpi r19,high(RAM_DICT_BASE)
    brlo FS_ABORT
    subi r20,low(RAM_DICT_BASE-133)
    sbci r21,high(RAM_DICT_BASE-133)
    andi r20,128
    lds r24,fs_top
    lds r25,fs_top+1
    sub r24,r20
    sbc r25,r21
    cpi r25,high(FS_MIN)
    brlo FS_ABORT
    sts fs_start,r24
    sts fs_start+1,r25
    movw r10,r24
    lds r8,fs_seed
    lds r9,fs_seed+1
    sts fs_count,ZERO
    ldi r24,low(RAM_DICT_BASE)
    ldi r25,high(RAM_DICT_BASE)
    movw r12,r24
    rjmp FS_ENTRY
FS_ABORT:
    lds r16,fs_sp+1
    out SPH,r16
    lds r16,fs_sp
    out SPL,r16
    sec
    ret

; Find the next RAM header above r12 by walking the strictly descending
; link chain. The end of the newest entry is HERE. All entries must fit.
FS_ENTRY:
    lds r14,ram_thread_here
    lds r15,ram_thread_here+1
    lds ZL,ram_latest
    lds ZH,ram_latest+1
FS_WALK:
    sbrc ZL,0
    rjmp FS_ABORT
    cp ZL,r14
    cpc ZH,r15
    brsh FS_ABORT
    cp ZL,r12
    cpc ZH,r13
    brlo FS_ABORT
    breq FS_GOT_END
    movw r14,ZL
    ld r18,Z+
    ld r19,Z
    movw ZL,r18
    rjmp FS_WALK
FS_GOT_END:
    movw XL,r12
    rcall FS_READ
    lds r16,fs_count
    inc r16
    sts fs_count,r16
    cpi r16,1
    brne FS_LINK
    or r18,r19
    brne FS_ABORT
    lds r18,fs_latest
    lds r19,fs_latest+1
    rjmp FS_WRITE_LINK
FS_LINK:
    rcall FS_TO_FLASH
    lsr r19
    ror r18
FS_WRITE_LINK:
    rcall FS_WORD
    rcall FS_READ
    tst r18
    breq FS_ABORT
    cpi r18,16
    brsh FS_ABORT
    mov r22,r18
    lsr r22
    rcall FS_WORD
FS_NAME:
    tst r22
    breq FS_XT
    rcall FS_READ
    rcall FS_WORD
    dec r22
    rjmp FS_NAME
FS_XT:
    rcall FS_READ
    cp r18,XL
    cpc r19,XH
    brne FS_INVALID
    rcall FS_READ
    sts fs_body,XL
    sts fs_body+1,XH
    ldi r16,low(RAM_DOCOL)
    ldi r17,high(RAM_DOCOL)
    cp r18,r16
    cpc r19,r17
    breq FS_COLON
    ldi r16,low(RAM_DOCON)
    ldi r17,high(RAM_DOCON)
    cp r18,r16
    cpc r19,r17
    brne FS_INVALID
    rcall FS_JUMP
    ldi r18,low(FS_CONSTANT)
    ldi r19,high(FS_CONSTANT)
    rcall FS_WORD
    rcall FS_READ
    rcall FS_WORD
    rjmp FS_ENTRY_DONE
FS_CONSTANT:
    adiw ZL,2
    lsl ZL
    rol ZH
    lpm r24,Z+
    lpm r25,Z
    jmp PUSH_CELL_NEXT
FS_JUMP:
    ldi r18,0x0C
    ldi r19,0x94
    rjmp FS_WORD
FS_INVALID:
    rjmp FS_ABORT
FS_COLON:
    rcall FS_JUMP
    ldi r18,low(DOCOL)
    ldi r19,high(DOCOL)
    rcall FS_WORD
FS_TOKEN:
    rcall FS_READ
    cpi r19,high(RAM_DICT_BASE)
    brlo FS_INVALID
    cpi r19,high(RAM_DICT_END)
    brsh FS_NATIVE
    ; RAM execution tokens must name a preceding definition's code field.
    movw ZL,r12
FS_REF:
    ld r20,Z+
    ld r21,Z
    movw ZL,r20
    cpi ZH,high(RAM_DICT_BASE)
    brlo FS_INVALID
    adiw ZL,2
    ld r16,Z
    subi r16,-6
    andi r16,0xFE
    add r20,r16
    adc r21,ZERO
    sbiw ZL,2
    cp r18,r20
    cpc r19,r21
    brne FS_REF
    subi r18,2
    sbci r19,0
    rcall FS_TO_FLASH
    lsr r19
    ror r18
    rcall FS_WORD
    rjmp FS_TOKEN
FS_NATIVE:
    ; Accept engine XTs and already committed Flash definitions only.
    cpi r19,high(FS_IMAGE_END)
    brlo FS_NATIVE_OK
    ldi r16,low(FS_IMAGE_END)
    ldi r17,high(FS_IMAGE_END)
    cp r18,r16
    cpc r19,r17
    brlo FS_NATIVE_OK
    cpi r19,high(FS_MAX/2)
    brsh FS_INVALID
    movw r20,r18
    lsl r20
    rol r21
    lds r16,fs_top
    lds r17,fs_top+1
    cp r20,r16
    cpc r21,r17
    brlo FS_INVALID
FS_NATIVE_OK:
    rcall FS_WORD
    ldi r16,low(XT_EXIT)
    ldi r17,high(XT_EXIT)
    cp r18,r16
    cpc r19,r17
    brne FS_CASE_0
    rjmp FS_EXIT
FS_CASE_0:
    ldi r16,low(LIT_RUNTIME)
    ldi r17,high(LIT_RUNTIME)
    cp r18,r16
    cpc r19,r17
    brne FS_CASE_1
    rjmp FS_LITERAL
FS_CASE_1:
    ldi r16,low(XT_DOT_QUOTE)
    ldi r17,high(XT_DOT_QUOTE)
    cp r18,r16
    cpc r19,r17
    brne FS_CASE_2
    rjmp FS_TEXT
FS_CASE_2:
    ldi r16,low(XT_S_QUOTE)
    ldi r17,high(XT_S_QUOTE)
    cp r18,r16
    cpc r19,r17
    brne FS_CASE_3
    rjmp FS_ABORT
FS_CASE_3:
    ldi r16,low(XT_BRANCH)
    ldi r17,high(XT_BRANCH)
    cp r18,r16
    cpc r19,r17
    brne FS_CASE_4
    rjmp FS_BRANCH
FS_CASE_4:
    ldi r16,low(XT_0BRANCH)
    ldi r17,high(XT_0BRANCH)
    cp r18,r16
    cpc r19,r17
    brne FS_CASE_5
    rjmp FS_BRANCH
FS_CASE_5:
    ldi r16,low(XT_LOOP_RUNTIME)
    ldi r17,high(XT_LOOP_RUNTIME)
    cp r18,r16
    cpc r19,r17
    brne FS_CASE_6
    rjmp FS_BRANCH
FS_CASE_6:
    ldi r16,low(XT_PLUS_LOOP_RUNTIME)
    ldi r17,high(XT_PLUS_LOOP_RUNTIME)
    cp r18,r16
    cpc r19,r17
    brne FS_CASE_7
    rjmp FS_BRANCH
FS_CASE_7:
    ldi r16,low(XT_QDO_RUNTIME)
    ldi r17,high(XT_QDO_RUNTIME)
    cp r18,r16
    cpc r19,r17
    brne FS_CASE_8
    rjmp FS_BRANCH
FS_CASE_8:
    rjmp FS_TOKEN
FS_EXIT:
    cp XL,r14
    cpc XH,r15
    breq FS_ENTRY_DONE
    rjmp FS_TOKEN
FS_LITERAL:
    rcall FS_READ
    rcall FS_WORD
    rjmp FS_TOKEN
FS_TEXT:
    rcall FS_READ
    tst r19
    brne FS_BAD_BODY
    mov r22,r18
    lsr r22
    adc r22,ZERO
    rcall FS_WORD
FS_CHARS:
    tst r22
    brne FS_MORE_TEXT
    rjmp FS_TOKEN
FS_MORE_TEXT:
    rcall FS_READ
    rcall FS_WORD
    dec r22
    rjmp FS_CHARS
FS_BRANCH:
    rcall FS_READ
    mov r16,r18
    andi r16,3
    brne FS_BAD_BODY
    lsr r19
    ror r18
    lds r16,fs_body
    lds r17,fs_body+1
    cp r18,r16
    cpc r19,r17
    brlo FS_BAD_BODY
    cp r18,r14
    cpc r19,r15
    brsh FS_BAD_BODY
    rcall FS_TO_FLASH
    rcall FS_WORD
    rjmp FS_TOKEN
FS_BAD_BODY:
    rjmp FS_ABORT
FS_ENTRY_DONE:
    cp XL,r14
    cpc XH,r15
    brne FS_BAD_BODY
    lds r16,ram_thread_here
    lds r17,ram_thread_here+1
    cp XL,r16
    cpc XH,r17
    breq FS_PAD
    movw r12,r14
    rjmp FS_ENTRY
FS_PAD:
    lds r24,fs_top
    lds r25,fs_top+1
    sbiw r24,6
FS_PAD_LOOP:
    cp r10,r24
    cpc r11,r25
    breq FS_TRAILER
    brsh FS_BAD_BODY
    ser r18
    ser r19
    rcall FS_WORD
    rjmp FS_PAD_LOOP
FS_TRAILER:
    lds r18,fs_start
    lds r19,fs_start+1
    rcall FS_WORD
    movw r18,r12
    rcall FS_TO_FLASH
    lsr r19
    ror r18
    rcall FS_WORD
    movw r18,r8
    rcall FS_WORD
    clc
    ret
FS_TO_FLASH:
    subi r18,low(RAM_DICT_BASE)
    sbci r19,high(RAM_DICT_BASE)
    lds r16,fs_start
    lds r17,fs_start+1
    add r18,r16
    adc r19,r17
    ret
FS_READ:
    cp XL,r14
    cpc XH,r15
    brsh FS_BAD_BODY
    ld r18,X+
    ld r19,X+
    ret
; Emit little endian. Preserve all but Z and r16:r17 across page flush.
FS_WORD:
    mov ZL,r10
    andi ZL,127
    ori ZL,low(fs_buffer)
    ldi ZH,high(fs_buffer)
    st Z+,r18
    st Z,r19
    mov r16,r18
    rcall FS_CRC
    mov r16,r19
    rcall FS_CRC
    ldi r16,2
    add r10,r16
    adc r11,ZERO
    mov r16,r10
    andi r16,127
    brne FS_WRITTEN
    lds r16,fs_mode
    tst r16
    breq FS_WRITTEN
    push XL
    push XH
    movw ZL,r10
    subi ZL,128
    sbci ZH,0
    ldi XL,low(fs_buffer)
    ldi XH,high(fs_buffer)
    ldi r16,1
    call FS_GATE
    brcs FS_IO_ERROR
    movw ZL,r10
    subi ZL,128
    sbci ZH,0
    ldi XL,low(fs_buffer)
    ldi XH,high(fs_buffer)
FS_VERIFY:
    lpm r16,Z+
    ld r17,X+
    cp r16,r17
    brne FS_IO_ERROR
    tst XL
    brne FS_VERIFY
    pop XH
    pop XL
FS_WRITTEN:
    ret
FS_IO_ERROR:
    rjmp FS_ABORT
