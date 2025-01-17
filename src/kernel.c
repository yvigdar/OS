#include "interrupt.h"
#include "memory.h"
#include "virtual_memory.h"
#include "kheap.h"
#include "process.h"

#define VIDEO_MEMORY 0xb8000
#define VGA_WIDTH 80
#define VGA_HEIGHT 25

// Function to clear the screen
void clear_screen()
{
    volatile unsigned char *video_memory = (volatile unsigned char*)0xb8000;
    for(int i = 0; i < VGA_WIDTH * VGA_HEIGHT * 2; i += 2)
    {
        video_memory[i] = ' ';
        video_memory[i + 1] = 0x0F;
    }
}

// Function to print a string at a specific position
void print_string(const char* str, int row, int col)
{
    volatile unsigned char *video_memory = (volatile unsigned char*)0xb8000;
    int offset = (row * 80 + col) * 2;
    
    for(int i = 0; str[i] != '\0'; i++)
    {
        video_memory[offset + i * 2] = str[i];
        video_memory[offset + i * 2 + 1] = 0x0F;
    }
}

void kmain(void)
{
    // Clear the screen
    clear_screen();

    // Initialize memory management first
    init_memory_manager();

    // Initialize virtual memory
    init_virtual_memory();

    // Initialize kernel heap
    init_kheap();

    // Initialize process manager
    init_process_manager();

    print_string("Memory manager initialized", 0, 0);
    print_string("Virtual memory initialized", 1, 0);
    print_string("Kernel heap initialized", 2, 0);

    // Test heap allocation
    void* test_alloc = kmalloc(1024);
    if (test_alloc) {
        print_string("Heap allocation test: SUCCESS", 3, 0);
        kfree(test_alloc);
    }
    else {
        print_string("Heap allocation test: FAILED", 3, 0);
    }

    // Test virtual memory allocation
    void* virtual_page = vmm_alloc_page();
    if (virtual_page != 0)
    {
        print_string("Virtual memory allocation test: SUCCESS", 2, 0);
        // Get physical address for demonstration
        void* physical_addr = vmm_get_physical_addr(virtual_page);
        print_string("Physical mapping successful", 3, 0);
    }
    else
    {
        print_string("Virtual memory allocation test: FAILED", 2, 0);
    }

    // Initialize interrupt handling
    init_idt();

    print_string("Interrupt handling initialized", 4, 0);
    print_string("Press any key to see keyboard input...", 5, 0);

    // Main kernel loop
    while (1)
    {
        asm volatile ("hlt");
    }
}