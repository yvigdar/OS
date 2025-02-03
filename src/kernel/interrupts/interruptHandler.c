#include "interruptHandler.h"
#include "keyboard.h"

void __attribute__((cdecl)) interruptHandler(struct CPUState* cpu, struct StackState* stack)
{
    int printToScreen = 1;

    switch(stack->interrupt)
    {
    case 0:
        logError("You cannot divide by 0");
        permhlt(); // Permanently halt the CPU 
        break;
    case 33: // Keyboard interrupt (IRQ1)
        keyboardHandleInterrupt();
        printToScreen = 0;
        break;
    default:
        printToScreen = 0;
        break;
    }

    // Print only if the interrupt was implemented
    if(printToScreen)
    { 
        logDebug("Interrupt handled %d", stack->interrupt);
    }
}
