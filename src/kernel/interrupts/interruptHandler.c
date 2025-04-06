#include "interruptHandler.h"

void __attribute__((cdecl)) interruptHandler(struct CPUState* cpu, struct StackState* stack)
{
    int printToScreen = 1;

    switch(stack->interrupt)
    {
    case 0:
        logError("You cannot divide by 0");
        permhlt(); // Permanently halt the CPU 
        break;
    case 33:  // This is IRQ1 (32 + 1) - Keyboard interrupt
        keyboardHandleInterrupt();
        printToScreen = 0;
        break;
    case 128: // System call interrupt
        cpu->eax = syscallHandler(cpu->edx, cpu->eax, cpu->ebx, cpu->ecx, cpu->esi);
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
