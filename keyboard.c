#include "keyboard.h"
#include "vga.h"
#include "io.h"
#include "pic.h"

/* --- Basic US QWERTY scan code map --- */
static const char keymap[128] = {
    0,   27, '1', '2', '3', '4', '5', '6', '7', '8', // 0x00 - 0x09
    '9','0','-','=', '\b','\t','q','w','e','r',       // 0x0A - 0x13
    't','y','u','i','o','p','[',']','\n',0,           // 0x14 - 0x1D
    'a','s','d','f','g','h','j','k','l',';',          // 0x1E - 0x27
    '\'','`',0,'\\','z','x','c','v','b','n',          // 0x28 - 0x31
    'm',',','.','/',0,'*',0,' ',                      // 0x32 - 0x39
};

/* Keyboard IRQ1 handler */
void keyboard_isr(void) {
    uint8_t scancode = inb(0x60); // read scan code

    // Ignore key releases
    if (scancode & 0x80) return;

    char c = keymap[scancode];
    if (c) print(&c); // print the character
}

/* Initialize keyboard: unmask IRQ1 in PIC */
void keyboard_init(void) {
    // Mask all IRQs except keyboard (IRQ1)
    outb(0x21, 0xFD); // 1111 1101
}
