#ifndef PIT_H
#define PIT_H

#include <stdint.h>

extern volatile uint32_t pit_ticks;

void pit_init(uint32_t frequency);
void pit_handler_c(void);
void pit_install(uint32_t frequency);
void delay(uint32_t ms);

#endif
