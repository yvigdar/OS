#ifndef PIC_H
#define PIC_H

#include "../io.h"

/* IRQ assignments for reference:
 * Master PIC (IRQ 0-7):
 * IRQ 0 - Timer
 * IRQ 1 - Keyboard
 * IRQ 2 - Cascade for Slave PIC
 * IRQ 3 - COM2
 * IRQ 4 - COM1
 * IRQ 5 - LPT2/Sound card
 * IRQ 6 - Floppy disk
 * IRQ 7 - LPT1/Available
 *
 * Slave PIC (IRQ 8-15):
 * IRQ 8  - Real Time Clock
 * IRQ 9  - Available
 * IRQ 10 - Available
 * IRQ 11 - Available
 * IRQ 12 - PS/2 Mouse
 * IRQ 13 - FPU/Coprocessor
 * IRQ 14 - Primary IDE
 * IRQ 15 - Secondary IDE
 */

/* picInitialize:
 * Initialize both PICs and remap their vectors.
 * Master PIC: IRQs 0-7  -> INT 0x20-0x27
 * Slave  PIC: IRQs 8-15 -> INT 0x28-0x2F
 */
void picInitialize(void);


/* picSetMask:
 * Sets the interrupt mask for a specific IRQ line
 *
 * @param irq The IRQ line to mask (0-15)
 * @param masked 1 to mask (disable) the IRQ, 0 to unmask (enable)
 */
void picSetMask(unsigned char irq, unsigned char masked);


/* pic1SetMasks:
 * Sets the interrupt masks for PIC 1
 * 
 * @param masks The byte that decides all the masks for PIC 1
 * */
void pic1SetMasks(unsigned char masks);


/* pic2SetMasks:
 * Sets the interrupt masks for PIC 2
 * 
 * @param masks The byte that decides all the masks for PIC 2
 * */
void pic2SetMasks(unsigned char masks);


/* picSendEOI:
 * Sends End Of Interrupt command to PIC(s)
 *
 * @param irq The IRQ that finished (0-15)
 */
void picSendEOI(unsigned char irq);


#endif
