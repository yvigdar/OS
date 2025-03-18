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
    case 33: // Keyboard interrupt (IRQ1)
        logInfo("Got to interrupt");
        keyboardHandleInterrupt();
        printToScreen = 0;
        break;
    case 0x80: // System call interrupt
        // Handle syscall - eax contains syscall number, other registers contain arguments
        cpu->eax = syscallHandler(cpu->eax, cpu->ebx, cpu->ecx, cpu->edx, cpu->esi);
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
