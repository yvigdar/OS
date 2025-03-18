#include "logger.h"
#include "paging/paging.h"
#include "paging/memoryManager.h"
#include "interrupts/idt.h"
#include "drivers/keyboard.h"
// Main function that will be called from the assembly file
void kmain(unsigned int kernel_physical_end)
{
    fbClearScreen(); // Clear the screen
    
    // Initialize the logger with wanted states
    loggerInit(LOG_DEBUG, LOG_DEBUG, 1);
    logInfo("Logger initialized");

    // Initialize proper virtual memory
    pagingInitialize(kernel_physical_end);
    logInfo("Paging initialized");

    // Initialize proper memory manager
    memoryInitialize(kernel_physical_end);
    logInfo("Memory manager initialized");
   
    // Initialize the interrupt descriptor table 
    idtInitialize(); 
    logInfo("Interrupts initialized");

    keyboardInitialize();
    logInfo("keyboard initialized");
    //logInfo("Memory Allocated: %d ", (unsigned int)allocateKernel());
    //logInfo("Memory Allocated: %d ", (unsigned int)allocateUser());
    //logInfo("Memory Allocated: %d ", (unsigned int)allocateUser());
    //logInfo("Memory Allocated: %d ", (unsigned int)allocateUser());
    //logInfo("Memory Allocated: %d ", (unsigned int)allocateUser());
    while(1)
    {

    }
}
