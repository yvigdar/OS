#include "serialPort.h"

/* Custom configurations */
static const unsigned short SERIAL_BAUD_RATE_DIVISOR = 0x02;    // Sets baud rate to 57600 Hz
static const unsigned char SERIAL_LINE_CONFIGURATION = 0x03;    // The port is set to have a data length of 8 bits, no parity bits, one stop bit and break control disabled.
static const unsigned char SERIAL_BUFFER_CONFIGURATION = 0xC7;  // Enables FIFO, clears the queues, 14 byte queue
static const unsigned char SERIAL_MODEM_CONFIGURATION = 0x03;   // Disables interrupts, tells the serial port we are ready to receive and send data


/* All the I/O ports are calculated relative to the data port. This is because
 * all serial ports (COM1, COM2, COM3, COM4) have their ports in the same
 * order, but they start at different values.
 * */

// Offsets for different COM ports
static const unsigned short SERIAL_DATA_PORT_OFFSET = 0;
static const unsigned short SERIAL_FIFO_COMMAND_PORT_OFFSET = 2;
static const unsigned short SERIAL_LINE_COMMAND_PORT_OFFSET = 3;
static const unsigned short SERIAL_MODEM_COMMAND_PORT_OFFSET = 4;
static const unsigned short SERIAL_LINE_STATUS_PORT_OFFSET = 5;

/* The I/O port commands */

/* SERIAL_LINE_ENABLE_DLAB:
 * Tells the serial port to expect first the highest 8 bits on the data port,
 * then the lowest 8 bits will follow
 * */
static const unsigned char SERIAL_LINE_ENABLE_DLAB = 0x80;


/* serialConfigureBaudRate:
 * Sets the speed of the data being sent.
 *
 * @param com The COM port to configure
 * @param divisor The divisor
 * */
static void serialConfigureBaudRate(unsigned short com, unsigned short divisor)
{
    outb(com + SERIAL_LINE_COMMAND_PORT_OFFSET, SERIAL_LINE_ENABLE_DLAB);
    outb(com + SERIAL_DATA_PORT_OFFSET, (divisor & 0xFF00) >> 8);
    outb(com + SERIAL_DATA_PORT_OFFSET, divisor & 0x00FF);
}

/* serialConfigureLine:
 * Configures the line of the given serial port.
 *
 * @param com The serial port to configure
 * @param config The byte the serial port will receive
 */
static void serialConfigureLine(unsigned short com, unsigned char config)
{
    /* Bit:     | 7 | 6 | 5 4 3 | 2 | 1 0 |
     * Content: | d | b | prty  | s | dl  | */

    outb(com + SERIAL_LINE_COMMAND_PORT_OFFSET, config);
}

/* serialConfigureBuffer:
 * Configures the serial port's buffer
 *
 * @param com The serial port's buffers to configure
 * @param config The byte containing the configuration
 * */
static void serialConfigureBuffer(unsigned short com, unsigned char config)
{
    /* Bit:     | 7 6 | 5  | 4 |  3  |  2  |  1  | 0 |
     * Content: | lvl | bs | r | dma | clt | clr | e | */

    outb(com + SERIAL_FIFO_COMMAND_PORT_OFFSET, config);
}

/* Configures the serial port's modem
 *
 * @param com The serial port to modify
 * @param config The byte containing the configuration
 * */
static void serialConfigureModem(unsigned short com, unsigned char config)
{
    /* Bit:     | 7 | 6 | 5  | 4  |  3  |  2  |  1  |  0  |
     * Content: | r | r | af | lb | ao2 | ao1 | rts | dtr | */

    outb(com + SERIAL_MODEM_COMMAND_PORT_OFFSET, config);
}

/* serialIsTransmitFIFOEmpty
 * Checks whether the transmit FIFO queue is empty or not for the given COM port.
 *
 * @param com The COM port
 * @return 0 if the transmit FIFO queue is not empty
 *         1 if the transmit FIFO queue is empty
 * */
static int serialIsTransmitFIFOEmpty(unsigned short com)
{
    /* 0x20 = 0010 0000 */
    // Get the bit that determines if the FIFO queue is empty
    return inb(com + SERIAL_LINE_STATUS_PORT_OFFSET) & 0x20;
}

void serialPutChar(unsigned short com, char data)
{
    // Wait until the transmit FIFO is empty
    while(!serialIsTransmitFIFOEmpty(com))
    { }
    
    // Write the data to the port
    outb(com + SERIAL_DATA_PORT_OFFSET, data);
}

void serialPrintLen(unsigned short com, const char* str, unsigned int len)
{
    for(unsigned int i = 0; i < len; i++)
    {
        serialPutChar(com, str[i]);
    }
}

void serialPrint(unsigned short com, const char* str)
{
    serialPrintLen(com, str, strlen(str));
}

void serialInitialize(unsigned short com)
{
    serialConfigureBaudRate(com, SERIAL_BAUD_RATE_DIVISOR);
    serialConfigureLine(com, SERIAL_LINE_CONFIGURATION);
    serialConfigureBuffer(com, SERIAL_BUFFER_CONFIGURATION);
    serialConfigureModem(com, SERIAL_MODEM_CONFIGURATION);
}

