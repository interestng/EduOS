#ifndef TIMER_H
#define TIMER_H

#include <stdint.h>
#include "isr.h"

// The base frequency of the PIT oscillator is ~1.193182 MHz
#define PIT_BASE_FREQUENCY 1193180

void init_timer(uint32_t freq);
uint32_t get_tick_count(void);

#endif
