#ifndef INTERRUPT_H
#define INTERRUPT_H

#include "types.h"
#include "keyboard.h"
#include "gdt_segments.h"
#include "timer.h"

// Define IDT size
#define IDT_SIZE 256

// IDT entry structure
struct idt_entry
{
    uint16_t base_low;
    uint16_t selector;
    uint8_t zero;
    uint8_t flags;
    uint16_t base_high;
} __attribute__((packed));

// IDTR structure
struct idtr
{
    uint16_t limit;
    uint32_t base;
} __attribute__((packed));

// Function declarations
void init_idt(void);
void idt_set_gate(uint8_t num, uint32_t base, uint16_t selector, uint8_t flags);

// External assembly functions
extern void interrupt_default(void);
extern void isr0(void);

// Port I/O functions
static inline uint8_t inb(uint16_t port)
{
    uint8_t ret;
    asm volatile ("inb %1, %0" : "=a"(ret) : "dN"(port));
    return ret;
}

static inline void outb(uint16_t port, uint8_t val)
{
    asm volatile ("outb %0, %1" : : "a"(val), "dN"(port));
}

#endif