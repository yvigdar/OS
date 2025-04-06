#include "logger.h"
#include "paging/paging.h"
#include "paging/memoryManager.h"
#include "interrupts/idt.h"
#include "drivers/keyboard.h"
#include "paging/heap.h"
#include "file_system/FAT32.h"
#include "paging/user_heap.h"
#include "file_system/file_descriptor.h"
#include "interrupts/syscall.h"
#include "userspace/cmd.h"

// Main function that will be called from the assembly file
void kmain(unsigned int kernel_physical_end)
{
    fbClearScreen(); // Clear the screen
    
    // Initialize the logger with wanted states
    loggerInit(LOG_DEBUG, LOG_DEBUG, 1);
    logInfo("Logger initialized");

    // Initialize proper memory manager
    memoryInitialize(kernel_physical_end);
    logInfo("Memory manager initialized");

    // Initialize proper virtual memory
    pagingInitialize(kernel_physical_end);
    logInfo("Paging initialized");

    idtInitialize();
    logInfo("Interrupts initialized");

    keyboardInitialize();
    logInfo("keyboard initialized");

    heapInitialize();
    logInfo("heap initialized");

    userHeapInitialize();
    logInfo("user heap initialized");

    ata_init();
    logInfo("ata initialized");

    FileSystem* fs = initialize_filesystem();
    logInfo("file system Initialized");

    fd_init_system(fs);
    logInfo("file descriptors Initialized");

    syscallInitialize(fs);
    logInfo("syscalls Initialized");

    fbClearScreen(); // Clear the screen
    __asm__ volatile("sti");
    run();
    while(1)
    {

    }

}
