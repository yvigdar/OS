#ifndef FRAMEBUFFER_H
#define FRAMEBUFFER_H

#include "../io.h"
#include "../file_system/helper.h"

/*
 * Simple driver to communicate with the Framebuffer hardware component
 */


/* fbMoveCursor:
 * Moves the cursor of the framebuffer to the given position
 *
 * @param x The new column position of the cursor
 * @param y The new row position of the cursor
 * */
void fbMoveCursor(unsigned short x, unsigned short y);


/* fbPutChar
 * Puts a char on the screen
 *
 * @param character The char you want to print
 * */
void fbPutChar(char character);


/* fbPrintLen
 * Prints a string to the screen
 *
 * @param str The string you want to write
 * @param len The length of the string
 * */
void fbPrintLen(const char* str, unsigned short len);


/* fbPrint
 * Prints a string to the screen
 * 
 * @param str The string you want to write
 * */
void fbPrint(const char* str);


/* fbClearScreen
 * Clears the screen
 * */
void fbClearScreen();


#endif
