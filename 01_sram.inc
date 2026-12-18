.dseg
.org 0x0100
; Forth memory
tib: .byte 256
last_cr: .byte 1
tib_len: .byte 1
parse_pos: .byte 1
token: .byte 16
token_len: .byte 1
; Forth return pointer lives permanently in r5:r4 (FRP_H:FRP_L).
ram_latest: .byte 2     ; SRAM byte address of newest RAM dictionary header
ram_here: .byte 2       ; alias pointer: next free unified dictionary byte
ram_thread_here: .byte 2 ; next free unified dictionary byte (HERE)
compile_mode: .byte 1    ; 0 interpreting, 1 compiling
compile_loop_depth: .byte 1 ; active compile-time counted loops (max 8)
compile_loop_heads: .byte 16 ; pointers to LEAVE-head cells on data stack
compile_old_thread: .byte 2 ; rollback pointer for compiled bodies
compile_old_here: .byte 2
compile_old_latest: .byte 2
number_lo: .byte 1
number_hi: .byte 1
number_sign: .byte 1
export_base: .byte 2 ; body origin for EXPORT offsets
export_cursor: .byte 2 ; last visited header during bulk EXPORT
; Compiler-only recovery state.
compile_discard: .byte 1
compile_dict_full: .byte 1
compile_old_y: .byte 2
autostart_active: .byte 1 ; startup thread in progress
fs_latest: .byte 2
fs_top: .byte 2
fs_seed: .byte 2
fs_start: .byte 2
fs_count: .byte 1
fs_mode: .byte 1
fs_body: .byte 2
fs_sp: .byte 2
.org 0x0280
fs_buffer: .byte 128
.org 0x0300
data_stack: .byte 256
.org 0x0400
return_stack: .byte 256
.org RAM_DICT_BASE
ram_dictionary: .byte RAM_DICT_SIZE
.org 0x0800
hardware_stack_reserve: .byte 256
