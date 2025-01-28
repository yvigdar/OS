#include "logger.h"

static const int BUFFER_SIZE = 12;

// Singleton logger instance
static struct {
    LogLevel frameBufferLevel;
    LogLevel serialPortLevel;
    int showDebugLevel;
} logger;

// Convert debug level to string
static const char* levelStrings[] = {
    "[DEBUG] ",
    "[INFO] ",
    "[WARN] ",
    "[ERROR] ",
    "[NONE] "
};

/* convertLevelToString:
 * Converts debug level to its string form
 *
 * @param logLevel The debug level to convert
 * @return The debug level in string form
 * */
static const char* convertLevelToString(LogLevel logLevel)
{
    return levelStrings[logLevel];
}

void loggerInit(LogLevel frameBufferLevel, LogLevel serialPortLevel, int showDebugLevel)
{
    logger.frameBufferLevel = frameBufferLevel;
    logger.serialPortLevel = serialPortLevel;
    logger.showDebugLevel = showDebugLevel;

    // Initialize the SERIAL_COM1
    serialInitialize(SERIAL_COM1);
}

void loggerSetFrameBufferLevel(LogLevel logLevel)
{
    logger.frameBufferLevel = logLevel;
}

void loggerSetSerialPortLevel(LogLevel logLevel)
{
    logger.serialPortLevel = logLevel;
}

/* directOutput:
 * Takes a string and directs the output to the framebuffer or serial
 *
 * @param printToBuffer If this is 1 it will print to the framebuffer
 * @param printToSerial If this is 1 it will print to the serial port
 * @param str The string to print
 * @param len The length to print
 * */
static void directOutput(unsigned char printToBuffer, unsigned char printToSerial, const char* str, unsigned int len)
{
    if(printToBuffer)
    {
        fbPrintLen(str, len);
    }
    if(printToSerial)
    {
        serialPrintLen(SERIAL_COM1, str, len);
    }
}

/* processPrint:
 * Processes the print so it can output it
 *
 * @param printToBuffer If this is 1 it will print to the framebuffer
 * @param printToSerial If this is 1 it will print to the serial port
 * @param format The string to process
 * @param args The args for the string
 * */
static void processPrint(unsigned char printToBuffer, unsigned char printToSerial, const char* format, va_list args)
{
    int formatLen = strlen(format);
    int previous = 0;
    int current = 0;
    char buffer[BUFFER_SIZE];
    char* tempStr = 0;

    while((current += strfind(format + current, formatLen - current, '%')) != CHAR_NOT_FOUND)
    {
        // Make sure current is in range
        if(++current >= formatLen)
        {
            break;
        }
        
        directOutput(printToBuffer, printToSerial, format + previous, current - previous - 1);

        switch(format[current])
        {
        case 'd':
        {
            // Print int
            int val = va_arg(args, int);
            intToString(val, buffer, BUFFER_SIZE);
            directOutput(printToBuffer, printToSerial, buffer, strlen(buffer));

            current++;
            break;
        }

        case 'f':
        {
            // Print float
            double val = va_arg(args, double); // Floats get promoted to doubles
            unsigned int leadingZeros = 0;
            intToString((int)val, buffer, BUFFER_SIZE);
            directOutput(printToBuffer, printToSerial, buffer, strlen(buffer));
            
            directOutput(printToBuffer, printToSerial, ".", 1); // Print a dot
            
            val -= (int)val;
            val *= 1000; // Print 3 digits after the dot
            intToString(((int)val % 1000), buffer, BUFFER_SIZE);
            
            leadingZeros = 3 - strlen(buffer);
            // Print leading zeros
            for(unsigned int i = 0; i < leadingZeros; i++)
            {
                fbPutChar('0');
            }

            directOutput(printToBuffer, printToSerial, buffer, 3 - leadingZeros);
            
            current++;
            break;
        }
        case 's':
        {
            // Print string
            tempStr = va_arg(args, char*);
            directOutput(printToBuffer, printToSerial, tempStr, strlen(tempStr));
            
            current++;
            break;
        }
        case 'c':
        {
            // Print char
            int c = va_arg(args, int); // Chars get promoted to ints
            if(printToBuffer)
            {
                fbPutChar(c);
            }
            if(printToSerial)
            {
                serialPutChar(SERIAL_COM1, c);
            }

            current++;
            break;
        }

        default:
            directOutput(printToBuffer, printToSerial, "%", 1);
            break;
        }

        previous = current;
    }
    
    directOutput(printToBuffer, printToSerial, format + previous, formatLen - previous);
    directOutput(printToBuffer, printToSerial, "\n", 1);
}

/* logWrite:
 * Writes the string to the wanted outputs
 *
 * @param logLevel The level of debug to print
 * @param format The wanted string to write
 * @param args The args given to the function
 * */
static void logWrite(LogLevel logLevel, const char* format, va_list args)
{
    unsigned char printToBuffer = 0;
    unsigned char printToSerial = 0;

    // Check if we should print to the framebuffer
    if(logger.frameBufferLevel <= logLevel)
    {
        if(logger.showDebugLevel)
        {
            fbPrint(convertLevelToString(logLevel));
        }
        printToBuffer = 1;
    }

    // Check if we should print to the serial port
    if(logger.serialPortLevel <= logLevel)
    {
        if(logger.showDebugLevel)
        {
            serialPrint(SERIAL_COM1, convertLevelToString(logLevel));
        }
        printToSerial = 1;
    }
    
    processPrint(printToBuffer, printToSerial, format, args);
}


/* Logging Functions */
/* They can accept an undefined amount of variables */

void logDebug(const char* format, ...)
{
    va_list args;
    va_start(args, format);
    logWrite(LOG_DEBUG, format, args);
    va_end(args);
}

void logInfo(const char* format, ...)
{
    va_list args;
    va_start(args, format);
    logWrite(LOG_INFO, format, args);
    va_end(args);
}

void logWarn(const char* format, ...)
{
    va_list args;
    va_start(args, format);
    logWrite(LOG_WARN, format, args);
    va_end(args);
}

void logError(const char* format, ...)
{
    va_list args;
    va_start(args, format);
    logWrite(LOG_ERROR, format, args);
    va_end(args);
}

