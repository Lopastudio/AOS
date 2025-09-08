; boot.asm
; Simple bootloader that loads kernel and switches to protected mode
[bits 16]
[org 0x7c00]

KERNEL_OFFSET equ 0x1000    ; Kernel load address

start:
    ; Set up segments - be very explicit
    cli                     ; Disable interrupts during setup
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0x7c00         ; Stack just below bootloader
    sti                     ; Re-enable interrupts

    ; Print boot message
    mov si, boot_msg
    call print_string

    ; Load kernel from disk - be more careful with parameters
    mov bx, KERNEL_OFFSET   ; Load kernel at 0x1000
    mov dh, 0               ; Head 0
    mov dl, 0x80            ; Drive 0 (assuming hard disk)
    mov ch, 0               ; Cylinder 0
    mov cl, 2               ; Sector 2 (after bootloader)
    mov al, 5               ; Load 5 sectors (2.5KB) to be safe
    mov ah, 0x02            ; BIOS read sectors function
    
    pusha                   ; Save registers
    int 0x13
    popa                    ; Restore registers
    
    jc disk_error          ; Jump if carry flag set (error)

    ; Verify kernel was loaded (simple check)
    mov ax, [KERNEL_OFFSET]
    cmp ax, 0x0000
    je kernel_load_error

    mov si, kernel_loaded_msg
    call print_string

    ; Switch to protected mode
    mov si, switching_msg
    call print_string
    
    cli                     ; Disable interrupts

    lgdt [gdt_descriptor]   ; Load GDT (pointer is 6 bytes: limit + base)

    ; Enable protected mode: set PE bit in CR0
    ; Note: using 32-bit register operations with operand-size prefix implicit for many assemblers
    mov eax, cr0
    or eax, 1               ; Set PE bit
    mov cr0, eax

    ; Far jump to clear pipeline and set CS to code selector
    jmp 0x08:protected_mode

disk_error:
    mov si, disk_error_msg
    call print_string
    jmp hang

kernel_load_error:
    mov si, kernel_error_msg
    call print_string
    jmp hang

print_string:
    pusha
    mov ah, 0x0e            ; BIOS teletype output
.loop:
    lodsb                   ; Load byte at SI into AL
    cmp al, 0
    je .done
    int 0x10                ; BIOS video interrupt
    jmp .loop
.done:
    popa
    ret

hang:
    hlt
    jmp hang

; -------------------------
; GDT - Global Descriptor Table
; layout: null, code, data
gdt_start:
    ; Null descriptor (required)
    dd 0x0
    dd 0x0

    ; Code segment descriptor (base=0, limit=4GB, executable, read, present, 4K, 32-bit)
gdt_code:
    dw 0xffff               ; Limit (bits 0-15)
    dw 0x0                  ; Base (bits 0-15)
    db 0x0                  ; Base (bits 16-23)
    db 10011010b            ; Access byte: present, ring 0, code, executable, readable
    db 11001111b            ; Granularity: 4k blocks, 32-bit
    db 0x0                  ; Base (bits 24-31)

    ; Data segment descriptor (base=0, limit=4GB, data, writable, present, 4K, 32-bit)
gdt_data:
    dw 0xffff               ; Limit (bits 0-15)
    dw 0x0                  ; Base (bits 0-15)
    db 0x0                  ; Base (bits 16-23)
    db 10010010b            ; Access byte: present, ring 0, data, writable
    db 11001111b            ; Granularity: 4k blocks, 32-bit
    db 0x0                  ; Base (bits 24-31)

gdt_end:

gdt_descriptor:
    dw gdt_end - gdt_start - 1    ; GDT size (limit)
    dd gdt_start                  ; GDT base address

; ---- Selectors (must be 0x08/0x10 for second/third descriptor)
; NOTE: These are selectors (index*8). Use the conventional values:
CODE_SEG equ 0x08
DATA_SEG equ 0x10

; Protected-mode entry (32-bit)
[bits 32]
protected_mode:
    ; Set up data segments in protected mode using selector values
    mov ax, DATA_SEG
    mov ds, ax
    mov ss, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    
    ; Set up stack pointer - use a safe location (stack in protected mode)
    mov esp, 0x90000        ; Stack at 576KB mark
    
    ; Clear direction flag
    cld
    
    ; Print success message to VGA directly (text-mode)
    mov esi, success_msg_32
    mov edi, 0xB8000        ; VGA text buffer
    mov ah, 0x0F            ; Attribute: white on black
.print_loop:
    lodsb
    cmp al, 0
    je .print_done
    stosb                   ; Store character
    mov al, ah
    stosb                   ; Store attribute
    jmp .print_loop
.print_done:
    
    ; Jump to kernel entry point (the kernel was loaded at KERNEL_OFFSET)
    ; Because we're in protected mode with flat segments, we can jump to the physical address.
    ; Use a far jump to 0x00001000 (KERNEL_OFFSET) by loading eip indirectly.
    jmp KERNEL_OFFSET

    ; If kernel returns, hang
    jmp $

; Data section
boot_msg db 'Bootloader starting...', 13, 10, 0
kernel_loaded_msg db 'Kernel loaded successfully', 13, 10, 0
switching_msg db 'Switching to protected mode...', 13, 10, 0
disk_error_msg db 'ERROR: Disk read failed!', 13, 10, 0
kernel_error_msg db 'ERROR: Kernel not found at load address!', 13, 10, 0
success_msg_32 db 'Protected mode active! Jumping to kernel...', 0

; Pad to 510 bytes and add boot signature
times 510-($-$$) db 0
dw 0xaa55
