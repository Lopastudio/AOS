global keyboard_isr_stub
extern keyboard_handler

keyboard_isr_stub:
    pusha                  ; save all general-purpose registers
    call keyboard_handler  ; call C handler
    popa                   ; restore registers
    mov al, 0x20
    out 0x20, al           ; send EOI to PIC
    iret
