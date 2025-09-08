; kernel_entry.asm - 32-bit entry stub that calls C kernel_main
; Assumes GDT selectors: code=0x08, data=0x10

[bits 32]
global _start
extern kernel_main

_start:
    ; Ensure segments are properly set up with data selector (0x10)
    mov ax, 0x10        ; Data segment selector (DATA_SEG)
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax
    
    ; Set up stack - use a safe address
    mov esp, 0x90000
    
    ; Clear direction flag
    cld
    
    ; Call the main kernel function
    call kernel_main
    
    ; If kernel_main returns, halt forever
.hang:
    hlt
    jmp .hang
