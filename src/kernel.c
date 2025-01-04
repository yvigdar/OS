#include "interrupt.h"
#include "memory.h"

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
    
    // Print initial memory status
    char mem_msg[32];
    uint32_t free_frames = get_free_frames_count();
    uint32_t free_kb = free_frames * 4;  // Each frame is 4KB
    
    print_string("Memory manager initialized", 0, 0);
    print_string("Free memory: ", 1, 0);
    
    // Convert free_kb to string and print it
    int pos = 0;
    if (free_kb >= 1024)
    {
        int free_mb = free_kb / 1024;
        print_string("MB: ", 1, 12);
        // Very simple number to string conversion
        mem_msg[pos++] = '0' + (free_mb / 10);
        mem_msg[pos++] = '0' + (free_mb % 10);
        mem_msg[pos] = '\0';
        print_string(mem_msg, 1, 16);
    }
    else
    {
        print_string("KB: ", 1, 12);
        // Convert KB to string
        mem_msg[pos++] = '0' + (free_kb / 10000) % 10;
        mem_msg[pos++] = '0' + (free_kb / 1000) % 10;
        mem_msg[pos++] = '0' + (free_kb / 100) % 10;
        mem_msg[pos++] = '0' + (free_kb / 10) % 10;
        mem_msg[pos++] = '0' + free_kb % 10;
        mem_msg[pos] = '\0';
        print_string(mem_msg, 1, 16);
    }
    
    // Initialize interrupt handling
    init_idt();
    
    print_string("Interrupt handling initialized", 2, 0);
    print_string("Press any key to see keyboard input...", 3, 0);

    // Test memory allocation
    void* test_frame = allocate_frame();
    if (test_frame != 0)
    {
        print_string("Memory allocation test: SUCCESS", 4, 0);
    }
    else
    {
        print_string("Memory allocation test: FAILED", 4, 0);
    }

    // Main kernel loop
    while(1)
    {
        asm volatile ("hlt");
    }
}