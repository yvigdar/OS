#ifndef KEYBOARD_H
#define KEYBOARD_H

#include "types.h"
#include "interrupt.h"
#include "gdt_segments.h"

// Keyboard interrupt handler
extern void keyboard_handler(void);
void keyboard_handler_main(void);

// Keyboard helpers
void init_keyboard(void);
char get_ascii_char(uint8_t scancode);

#endif