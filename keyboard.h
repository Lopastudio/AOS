#ifndef KEYBOARD_H
#define KEYBOARD_H

#include <stdint.h>

/* Initialize keyboard driver */
void keyboard_init(void);

/* Keyboard IRQ1 handler called by assembly ISR wrapper */
void keyboard_isr(void);

#endif // KEYBOARD_H
