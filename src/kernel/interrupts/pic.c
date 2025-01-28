#include "pic.h"

/* Custom configurations */
static const unsigned short PIC1_PORT = 0x20;    // Master PIC command/status port
static const unsigned short PIC2_PORT = 0xA0;    // Slave PIC command/status port
static const unsigned short PIC1_DATA = 0x21;    // Master PIC data port
static const unsigned short PIC2_DATA = 0xA1;    // Slave PIC data port

/* PIC initialization values */
static const unsigned char PIC_INIT = 0x11;      // Start initialization sequence
static const unsigned char PIC_MODE_8086 = 0x01; // Use 8086 mode

/* Default vectors after remapping */
static const unsigned char PIC1_VECTOR_REMAP = 0x20;   // Master PIC vector offset (32)
static const unsigned char PIC2_VECTOR_REMAP = 0x28;   // Slave PIC vector offset (40)

void picInitialize(void)
{
    // Start initialization sequence for both PICs
    outb(PIC1_PORT, PIC_INIT);
    outb(PIC2_PORT, PIC_INIT);

    // Set vector offsets
    outb(PIC1_DATA, PIC1_VECTOR_REMAP);    // Master: INT 32-39
    outb(PIC2_DATA, PIC2_VECTOR_REMAP);    // Slave:  INT 40-47

    // Tell Master PIC there is a slave at IRQ2
    outb(PIC1_DATA, 0x04);    // 00000100 - Slave at IRQ2
    outb(PIC2_DATA, 0x02);    // 00000010 - Slave ID 2

    // Set 8086 mode
    outb(PIC1_DATA, PIC_MODE_8086);
    outb(PIC2_DATA, PIC_MODE_8086);
}

void picSetMask(unsigned char irq, unsigned char masked)
{
    unsigned short port;
    unsigned char mask;

    // Select the appropriate PIC
    if (irq < 8)
    {
        port = PIC1_DATA;
   }
    else
    {
        port = PIC2_DATA;
        irq -= 8;
    }

    // Read current mask
    mask = inb(port);

    // Set or clear mask bit
    if (masked)
        mask |= (1 << irq);
    else
        mask &= ~(1 << irq);

    outb(port, mask);
}

void pic1SetMasks(unsigned char masks)
{
    outb(PIC1_DATA, masks); // Send to the PIC 1 data port the masks 
}

void pic2SetMasks(unsigned char masks)
{
    outb(PIC2_DATA, masks); // Send to the PIC 2 data port the masks
}

void picSendEOI(unsigned char irq)
{
    // For IRQs 8-15, we need to send EOI to both PICs
    if (irq >= 8)
        outb(PIC2_PORT, 0x20);

    outb(PIC1_PORT, 0x20);
}



