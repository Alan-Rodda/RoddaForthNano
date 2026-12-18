; Classic Nano digital I/O. Routines share a checked Flash table lookup.
; r18 operation, r19 bit mask, Z data-space PINx address.
; The foreground-only engine owns the I/O registers, interrupts disabled.
MakeDef "INPUT"
XT_GPIO_INPUT:
    ldi r18,0
    rjmp GPIO_ONE
MakeDef "OUTPUT"
XT_GPIO_OUTPUT:
    ldi r18,1
    rjmp GPIO_ONE
MakeDef "PULLUP"
XT_GPIO_PULLUP:
    ldi r18,2
    rjmp GPIO_ONE
MakeDef "HIGH"
XT_GPIO_HIGH:
    ldi r18,3
    rjmp GPIO_ONE
MakeDef "LOW"
XT_GPIO_LOW:
    ldi r18,4
    rjmp GPIO_ONE
MakeDef "TOGGLE"
XT_GPIO_TOGGLE:
    ldi r18,5
    rjmp GPIO_ONE
MakeDef "PIN@"
XT_GPIO_READ:
    ldi r18,6
GPIO_ONE:
    ldi r16,high(data_stack+2)
    cpi YL,low(data_stack+2)
    cpc YH,r16
    brsh GPIO_LOOKUP
    jmp WORD_UNDERFLOW_NEXT
MakeDef "PIN!"
XT_GPIO_WRITE:
    ldi r18,7
    ldi r16,high(data_stack+4)
    cpi YL,low(data_stack+4)
    cpc YH,r16
    brsh GPIO_LOOKUP
    jmp WORD_UNDERFLOW_NEXT
GPIO_LOOKUP:
    ; Validate the whole cell before consuming anything or touching I/O.
    movw XL,YL
    ld r17,-X
    ld r16,-X
    tst r17
    brne GPIO_INVALID
    subi r16,2
    cpi r16,18
    brsh GPIO_INVALID
    movw YL,XL
    lsl r16
    ldi ZL,low(GPIO_TABLE*2)
    ldi ZH,high(GPIO_TABLE*2)
    add ZL,r16
    adc ZH,ZERO
    lpm r16,Z+
    lpm r19,Z
    mov ZL,r16
    clr ZH
    cpi r18,6
    breq GPIO_READ
    cpi r18,5
    breq GPIO_TOGGLE
    cpi r18,3
    brlo GPIO_MODE
    breq GPIO_HIGH
    cpi r18,4
    breq GPIO_LOW
    ld r17,-Y
    ld r16,-Y
    or r16,r17
    brne GPIO_HIGH
    rjmp GPIO_LOW
GPIO_INVALID:
    ldi ZL,low(GPIO_ERROR*2)
    ldi ZH,high(GPIO_ERROR*2)
    jmp ERROR_PRINT_NEXT
GPIO_READ:
    ld r16,Z
    and r16,r19
    breq GPIO_RESULT
    ser r16
GPIO_RESULT:
    st Y+,r16
    st Y+,r16
    jmp NEXT
GPIO_TOGGLE:
    ; A one written to PINx toggles only the corresponding PORTx bit.
    st Z,r19
    jmp NEXT
GPIO_MODE:
    ldd r16,Z+1
    cpi r18,1
    breq GPIO_OUTPUT
    ; Release the driver before selecting the input pull-up.
    mov r17,r19
    com r17
    and r16,r17
    std Z+1,r16
    tst r18
    breq GPIO_LOW
GPIO_HIGH:
    ldd r16,Z+2
    or r16,r19
    std Z+2,r16
    jmp NEXT
GPIO_LOW:
    ldd r16,Z+2
    com r19
    and r16,r19
    std Z+2,r16
    jmp NEXT
GPIO_OUTPUT:
    or r16,r19
    std Z+1,r16
    jmp NEXT
GPIO_ERROR:
    .db " invalid pin (2-19)",13,10,0
GPIO_TABLE:
    ; D2-D7, D8-D13, A0-A5. PINx, DDRx and PORTx are consecutive.
    .db PIND+32,4,PIND+32,8,PIND+32,16,PIND+32,32,PIND+32,64,PIND+32,128
    .db PINB+32,1,PINB+32,2,PINB+32,4,PINB+32,8,PINB+32,16,PINB+32,32
    .db PINC+32,1,PINC+32,2,PINC+32,4,PINC+32,8,PINC+32,16,PINC+32,32
