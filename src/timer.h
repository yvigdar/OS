#ifndef TIMER_H
#define TIMER_H

#include "types.h"
#include "process.h"

// Timer frequency (Hz)
#define TIMER_FREQUENCY 100

// Initialize timer
void init_timer(uint32_t frequency);

// Timer interrupt handler
extern void timer_handler(void);

#endif