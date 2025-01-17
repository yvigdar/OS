#include "interrupt.h"

struct idt_entry idt[IDT_SIZE];
struct idtr idtr;

// Function to set up an IDT gate
void idt_set_gate(uint8_t num, uint32_t base, uint16_t selector, uint8_t flags)
{
    idt[num].base_low = base & 0xFFFF;
    idt[num].base_high = (base >> 16) & 0xFFFF;
    idt[num].selector = selector;
    idt[num].zero = 0;
    idt[num].flags = flags;
}

// Initialize IDT
void init_idt(void)
{
    // Set up IDTR
    idtr.limit = (sizeof(struct idt_entry) * IDT_SIZE) - 1;
    idtr.base = (uint32_t)&idt;

    // Clear IDT
    for (int i = 0; i < IDT_SIZE; i++)
    {
        idt_set_gate(i, (uint32_t)interrupt_default, KERNEL_CODE_SEGMENT, 0x8E);
    }

    // Set up interrupts
    idt_set_gate(0, (uint32_t)isr0, KERNEL_CODE_SEGMENT, 0x8E);  // Division by zero
    idt_set_gate(14, (uint32_t)isr14, KERNEL_CODE_SEGMENT, 0x8E); // Page fault

    // Remap PIC(Programmable Interrupt Controller)
    outb(0x20, 0x11);  // Initialize master PIC
    outb(0xA0, 0x11);  // Initialize slave PIC
    outb(0x21, 0x20);  // Master PIC vector offset (32)
    outb(0xA1, 0x28);  // Slave PIC vector offset (40)
    outb(0x21, 0x04);  // Tell Master PIC there's a slave at IRQ2
    outb(0xA1, 0x02);  // Tell Slave PIC its cascade identity
    outb(0x21, 0x01);  // Set master to 8086 mode
    outb(0xA1, 0x01);  // Set slave to 8086 mode

    // Initialize timer (IRQ0)
    init_timer(TIMER_FREQUENCY);

    // Initialize keyboard (IRQ1)
    init_keyboard();

    // Mask interrupts: Enable only timer (IRQ0) and keyboard (IRQ1)
    outb(0x21, 0xFC);  // Enable IRQ0 and IRQ1
    outb(0xA1, 0xFF);  // Disable all slave PIC interrupts

    // Load IDT
    asm volatile ("lidt %0" : : "m"(idtr));

    // Enable interrupts
    asm volatile ("sti");
}
