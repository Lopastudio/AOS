#include "io.h"
#include "pic.h"
#include "pit.h"
#include "vga.h"   // include VGA animation
#include "sound.h"

/* --- PIT constants --- */
#define PIT_CHANNEL0 0x40
#define PIT_COMMAND  0x43
#define PIT_FREQ     1193182U

volatile uint32_t pit_ticks = 0;

void pit_init(uint32_t frequency) {
    uint32_t divisor = PIT_FREQ / frequency;
    uint8_t lo = divisor & 0xFF;
    uint8_t hi = (divisor >> 8) & 0xFF;

    // Mode: channel 0, lobyte/hibyte, mode 3 (square wave)
    outb(PIT_COMMAND, 0x36);
    outb(PIT_CHANNEL0, lo);
    outb(PIT_CHANNEL0, hi);
}

/* Called from assembly IRQ0 wrapper */
void pit_handler_c(void) {
    pit_ticks++;

    // Animate VGA screen
    // vga_animation_tick();

    speaker_tick();        // update speaker state

    // Send EOI to PIC
    outb(0x20, 0x20);
}

/* Initialize PIT at given frequency and enable IRQ0 */
void pit_install(uint32_t frequency) {
    pic_unmask_only_irq0();
    pit_init(frequency);
}

/* Delay using PIT ticks (ms) */
void delay(uint32_t ms) {
    uint32_t start = pit_ticks;
    while ((pit_ticks - start) < ms) {
        __asm__ __volatile__("hlt");
    }
}
