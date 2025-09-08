#include "idt.h"

static struct idt_entry idt[256];
static struct idt_ptr idtp;

extern void isr_irq0(void);

void idt_set_gate(uint8_t num, uint32_t base, uint16_t sel, uint8_t flags) {
    idt[num].base_lo = base & 0xFFFF;
    idt[num].sel     = sel;
    idt[num].always0 = 0;
    idt[num].flags   = flags;
    idt[num].base_hi = (base >> 16) & 0xFFFF;
}

void idt_init(void) {
    idtp.limit = (sizeof(struct idt_entry) * 256) - 1;
    idtp.base  = (uint32_t)&idt;

    // Blank all gates
    for (int i = 0; i < 256; i++) {
        idt_set_gate(i, 0, 0x08, 0);
    }

    // Install PIT handler (IRQ0 -> vector 0x20)
    idt_set_gate(0x20, (uint32_t)isr_irq0, 0x08, 0x8E);

    __asm__ __volatile__("lidtl (%0)" : : "r"(&idtp));
}
