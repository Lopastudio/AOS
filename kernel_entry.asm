; kernel_entry.asm - More robust kernel entry point
[bits 32]
[extern kernel_main]

global _start

section .text

_start:
    ; Ensure segments are properly set up
    mov ax, 0x10        ; Data segment selector
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax
    
    ; Set up stack - use a safe address
    mov esp, 0x90000
    
    ; Clear direction flag
    cld
    
    ; Enable interrupts (optional, but good practice)
    ; sti
    
    ; Call the main kernel function
    call kernel_main
    
    ; If kernel_main returns, halt forever
.hang:
    hlt
    jmp .hang