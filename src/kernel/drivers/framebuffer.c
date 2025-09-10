#include "framebuffer.h"

static char* FB_ADDRESS = (char*)0xC00B8000;  // Virtual address of the framebuffer

// Amount of rows and columns in the framebuffer
static const int FB_COLUMNS = 80;
static const int FB_ROWS = 25;

// Some colors
static const unsigned char FB_BLACK = 0;
static const unsigned char FB_LIGHT_GRAY = 0x7;
// static const unsigned char FB_WHITE = 0xF;

// The I/O ports
static const unsigned short FB_COMMAND_PORT =   0x3D4;
static const unsigned short FB_DATA_PORT =      0x3D5;

// The I/O port commands
static const unsigned char FB_HIGHER_BYTE_COMMAND = 14;
static const unsigned char FB_LOWER_BYTE_COMMAND = 15;

// Keep track of the current position
static unsigned char currentRow = 0;
static unsigned char currentColumn = 0;

// Private function to write a value to a cell in the framebuffer
static void fbWriteCell(unsigned int i, char c, unsigned char fg, unsigned char bg)
{
    // Writes the char to the wanted location in the framebuffer
    FB_ADDRESS[i * 2] = c;
    FB_ADDRESS[i * 2 + 1] = ((bg & 0x0F) << 4) | (fg & 0x0F);
}

// Private function to move the cursor to a new position
static void fbMoveCursorHelper(unsigned short pos)
{
    outb(FB_COMMAND_PORT, FB_HIGHER_BYTE_COMMAND);
    outb(FB_DATA_PORT, (pos & 0xFF00) >> 8);
    outb(FB_COMMAND_PORT, FB_LOWER_BYTE_COMMAND);
    outb(FB_DATA_PORT, pos & 0x00FF);
}

// Private function that will scroll the screen by the wanted amount
static void fbScroll(unsigned char amount)
{
    // Validate input
    if(amount >= FB_ROWS) return;

    int cellsToGo = FB_COLUMNS * (FB_ROWS - amount) * 2;
    int offset = FB_COLUMNS * amount * 2;

    // Loop every character and take a character that is in a few rows under it
    for(int i = 0; i < cellsToGo; i += 2)
    {
        FB_ADDRESS[i] = FB_ADDRESS[i + offset];
        FB_ADDRESS[i + 1] = FB_ADDRESS[i + offset + 1];
    }

    currentRow -= amount; // Update the current row
}

// Private function to increment the current row and scroll if needed
static void incrementRow()
{
    currentColumn = 0;
    if(++currentRow >= FB_ROWS)
    {
        fbScroll(1);
    }
}

// Private function to increment the current column
static void incrementColumn()
{
    if(++currentColumn >= FB_COLUMNS)
    {
        incrementRow();
    }
}

// Private function that will update the cursors position
static void updateCursor()
{
    fbMoveCursor(currentColumn, currentRow);
}

void fbMoveCursor(unsigned short x, unsigned short y)
{
    fbMoveCursorHelper(y * FB_COLUMNS + x);
}

void fbPutChar(char character)
{
    if(character == '\n')
    {
        // New line    
        incrementRow();
    }
    else
    {
        // Write to the cell and increment the column
        fbWriteCell(currentRow * FB_COLUMNS + currentColumn, character, FB_LIGHT_GRAY, FB_BLACK);
        incrementColumn();
    }
   
    // Update cursor position
    updateCursor();
}

void fbPrintLen(const char* str, unsigned short len)
{
    // Put all the chars on screen
    for(int i = 0; i < len && str[i] != '\0'; i++)
    {
        if(str[i] == '\n')
        {
            // Increment the row
            incrementRow();
            continue; // Skip the rest
        }
        fbWriteCell(currentRow * FB_COLUMNS + currentColumn, str[i], FB_LIGHT_GRAY, FB_BLACK);

        // Increment the column after every loop
        incrementColumn();
    }

    // Update cursors position
    updateCursor();
}


void fbPrint(const char* str)
{
    // Call fbPrint with the string length
    fbPrintLen(str, strlen(str));
}


void fbClearScreen()
{
    int cells = FB_COLUMNS * FB_ROWS * 2;

    // Loop through everything and clear it
    for(int i = 0; i < cells; i += 2)
    {
        FB_ADDRESS[i] = ' ';
        FB_ADDRESS[i + 1] = FB_LIGHT_GRAY;
    }

    currentRow = 0;
    currentColumn = 0;
}

