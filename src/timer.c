#include "timer.h"
#include "interrupt.h"

static uint32_t tick = 0;

void init_timer(uint32_t frequency) {
    // The PIT chip uses a 1.193182 MHz clock
    uint32_t divisor = 1193180 / frequency;

    // Send command byte
    outb(0x43, 0x36);  // Command: Channel 0, lobyte/hibyte, rate generator

    // Send divisor
    outb(0x40, (uint8_t)(divisor & 0xFF));         // Low byte
    outb(0x40, (uint8_t)((divisor >> 8) & 0xFF));  // High byte

    // Register timer handler
    idt_set_gate(32, (uint32_t)timer_handler, KERNEL_CODE_SEGMENT, 0x8E);

    // Enable timer IRQ
    outb(0x21, inb(0x21) & ~0x01);
}

void timer_handler_main(void) {
    tick++;

    // Schedule every 10ms (assuming 100Hz timer)
    if (tick % 1 == 0) {  // Adjust this value to change scheduling frequency
        schedule();
    }

    // Send EOI
    outb(0x20, 0x20);
}