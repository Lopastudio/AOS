; isr.asm - Interrupt Service Routine wrappers for PIT and Keyboard
; NASM syntax, 32-bit protected mode

BITS 32
global isr_irq0
global isr_irq1

extern pit_handler_c
extern keyboard_isr
extern outb

; ----------------------
; IRQ0 - PIT handler
; ----------------------
isr_irq0:
    pusha                  ; push general purpose registers
    call pit_handler_c     ; call C PIT handler
    popa                   ; restore registers

    ; Send EOI to PIC
    mov al, 0x20
    out 0x20, al           ; master PIC command port

    iretd                  ; return from interrupt

; ----------------------
; IRQ1 - Keyboard handler
; ----------------------
isr_irq1:
    pusha                  ; save registers
    call keyboard_isr      ; call C keyboard handler
    popa                   ; restore registers

    ; Send EOI to PIC
    mov al, 0x20
    out 0x20, al           ; master PIC command port

    iretd                  ; return from interrupt
