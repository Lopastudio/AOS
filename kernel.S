/* kernel.S - minimal ISR wrapper for IRQ0 */
.global isr_irq0
.type isr_irq0, @function

isr_irq0:
    pusha
    pushl %ds
    pushl %es
    pushl %fs
    pushl %gs

    mov $0x10, %ax
    mov %ax, %ds
    mov %ax, %es
    mov %ax, %fs
    mov %ax, %gs

    call pit_handler_c

    popl %gs
    popl %fs
    popl %es
    popl %ds
    popa
    iret
