#include "interrupt.h"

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

void kmain()
{
    // Clear the screen
    clear_screen();
    
    // Initialize interrupt handling
    init_idt();
    
    // Print welcome message
    print_string("Kernel loaded with interrupt support!", 0, 0);
    print_string("Press any key to see keyboard input...", 1, 0);
    
    // Main kernel loop
    while(1)
    {
        asm volatile ("hlt");
    }
}