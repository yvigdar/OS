#include "logger.h"
#include "interrupts/idt.h"
#include "drivers/keyboard.h"

// Main function that will be called from the assembly file
void kmain()
{
    fbClearScreen(); // Clear the screen
    
    // Initialize the logger with wanted states
    loggerInit(LOG_DEBUG, LOG_DEBUG, 1);
    logInfo("Logger initialized");
    
    idtInitialize(); 
    logInfo("Interrupts initialized");

    keyboardInitialize();
    logInfo("Keyboard initialized");
}
