#ifndef SERIALPORT_H
#define SERIALPORT_H

#include "../io.h"
#include "../file system/helper.h"

/* All the I/O ports are calculated relative to the data port. This is because
 * all serial ports (COM1, COM2, COM3, COM4) have their ports in the same
 * order, but they start at different values.
 * */

// Defining some of the serial ports
#define SERIAL_COM1 0x3F8


/* serialPutChar:
 * Writes a byte to the serial port
 *
 * @param com The COM port to write to
 * @param data The byte to write
 * */
void serialPutChar(unsigned short com, char data);


/* serialPrintLen:
 * Writes a string to the serial port using a length
 *
 * @param com The COM port to write to
 * @param str The string to write
 * @param len The length to print
 */
void serialPrintLen(unsigned short com, const char* str, unsigned int len);

/* serialPrint:
 * Prints a string to the serial port
 *
 * @param com The COM port to write to
 * @param str The null-terminated string to write
 * */
void serialPrint(unsigned short com, const char* str);


/* serialInitialize:
 * Initializes the serial initializes
 * @param com The COM to initialize
 * */
void serialInitialize(unsigned short com);


#endif
