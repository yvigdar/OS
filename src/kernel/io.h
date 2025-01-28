#ifndef IO_H
#define IO_H

/*
 * Sends the given data to the given I/O port. Defined in io.s
 * */
extern void __attribute__((cdecl)) outb(unsigned short port, unsigned char data);

/*
 * Gets a byte from the given I/O port. Defined in io.s
 * */
extern unsigned char __attribute__((cdecl)) inb(unsigned short port);

#endif
