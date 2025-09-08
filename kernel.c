#include <stdint.h>
#include "vga.h"
#include "idt.h"
#include "pic.h"
#include "pit.h"
#include "sound.h"

/* --- VGA strings --- */
static const char *welcome_msg = "";
static const char *boot_msg    = "";

/* -------- kernel entry point -------- */
void kernel_main(void)
{
    /* --- Set up interrupt system --- */
    idt_init();
    pic_remap(0x20, 0x28);
    pit_install(1000); // PIT @ 1000 Hz

    __asm__ __volatile__("sti"); // enable CPU interrupts

    draw_vga_test_pattern();

    delay(1000);

    /* --- Show static intro screen --- */
    clear_screen();
    speaker_init();
    speaker_play(440);
    speaker_stop();
    set_color(VGA_WHITE, VGA_BLACK);
    print("Welcome to AOS!\n");
    print("Written by Patrik Nagy & Bruno Rybarsky");

     // optional 1-second pause before animation

    /* --- From this point, PIT-driven animation takes over --- */
    // The PIT handler calls vga_animation_tick() on every tick.
    
    /* --- Idle loop --- */
    while (1) {
        __asm__ __volatile__("hlt"); // wait for next interrupt
    }
}
