#ifndef LOGGER_H
#define LOGGER_H

#include "drivers/framebuffer.h"
#include "drivers/serialPort.h"
#include "vaargs.h"

typedef enum {
    LOG_DEBUG,
    LOG_INFO,
    LOG_WARN,
    LOG_ERROR,
    LOG_NONE
} LogLevel;


/* Singleton that will help us debug */


/* loggerInit:
 * Function that will intialize the Logger struct
 *
 * @param frameBufferLevel The debugging level for the framebuffer
 * @param serialPortLevel The debugging level for the com1 serial port
 * @param showDebugLevel If on, the output will show which debug level printed it.
 */
void loggerInit(LogLevel frameBufferLevel, LogLevel serialPortLevel, int showDebugLevel);


/* loggerSetFrameBufferLevel:
 * Sets the debug level for the framebuffer
 * 
 * @param logLevel The new wanted debug level
 */
void loggerSetFrameBufferLevel(LogLevel logLevel);


/* loggerSetSerialPortLevel:
 * Sets the debug level for the serial port output
 * 
 * @param logLevel The new wanted debug level
 */
void loggerSetSerialPortLevel(LogLevel logLevel);


/* Logger print functions */
void logDebug(const char* format, ...);
void logInfo(const char* format, ...);
void logWarn(const char* format, ...);
void logError(const char* format, ...);


#endif

