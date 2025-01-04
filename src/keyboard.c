#include "keyboard.h"

#define KEYBOARD_DATA_PORT 0x60
#define KEYBOARD_STATUS_PORT 0x64

// Video memory address
static uint16_t* const VIDEO_MEMORY = (uint16_t*)0xb8000;
static const int VGA_WIDTH = 80;
static const int VGA_HEIGHT = 25;

// Keep track of cursor position
static int cursor_x = 0;
static int cursor_y = 0;

// Keyboard states
static bool shift_pressed = false;
static bool caps_lock = false;

// Scancode to ASCII mapping tables
static const char ascii_low[] = {
    0, 0, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', '\b',
    '\t', 'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', '\n',
    0, 'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'', '`',
    0, '\\', 'z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '/', 0,
    '*', 0, ' '
};

static const char ascii_high[] = {
    0, 0, '!', '@', '#', '$', '%', '^', '&', '*', '(', ')', '_', '+', '\b',
    '\t', 'Q', 'W', 'E', 'R', 'T', 'Y', 'U', 'I', 'O', 'P', '{', '}', '\n',
    0, 'A', 'S', 'D', 'F', 'G', 'H', 'J', 'K', 'L', ':', '"', '~',
    0, '|', 'Z', 'X', 'C', 'V', 'B', 'N', 'M', '<', '>', '?', 0,
    '*', 0, ' '
};

// Updates the hardware cursor position
static void update_cursor(void)
{
    uint16_t pos = cursor_y * VGA_WIDTH + cursor_x;
    
    outb(0x3D4, 0x0F);
    outb(0x3D5, (uint8_t)(pos & 0xFF));
    outb(0x3D4, 0x0E);
    outb(0x3D5, (uint8_t)((pos >> 8) & 0xFF));
}

// Scrolls the screen if needed
static void scroll(void)
{
    if (cursor_y >= VGA_HEIGHT)
    {
        // Move everything up one line
        for (int i = 0; i < (VGA_HEIGHT - 1) * VGA_WIDTH; i++)
        {
            VIDEO_MEMORY[i] = VIDEO_MEMORY[i + VGA_WIDTH];
        }
        
        // Clear the last line
        for (int i = (VGA_HEIGHT - 1) * VGA_WIDTH; i < VGA_HEIGHT * VGA_WIDTH; i++)
        {
            VIDEO_MEMORY[i] = (uint16_t)' ' | (uint16_t)(0x07 << 8);
        }
        
        cursor_y = VGA_HEIGHT - 1;
    }
}

// Handles a single character
static void putchar(char c)
{
    uint16_t attribute = 0x0F00;  // White on black
    
    if (c == '\b')
    {
        if (cursor_x > 0)
        {
            cursor_x--;
            VIDEO_MEMORY[cursor_y * VGA_WIDTH + cursor_x] = ' ' | attribute;
        }
        else if (cursor_y > 0)
        {
            cursor_y--;
            cursor_x = VGA_WIDTH - 1;
            VIDEO_MEMORY[cursor_y * VGA_WIDTH + cursor_x] = ' ' | attribute;
        }
    }
    else if (c == '\t')
    {
        cursor_x = (cursor_x + 8) & ~(8 - 1);
    }
    else if (c == '\r')
    {
        cursor_x = 0;
    }
    else if (c == '\n')
    {
        cursor_x = 0;
        cursor_y++;
    }
    else if (c >= ' ')
    {
        VIDEO_MEMORY[cursor_y * VGA_WIDTH + cursor_x] = c | attribute;
        cursor_x++;
    }
    
    if (cursor_x >= VGA_WIDTH)
    {
        cursor_x = 0;
        cursor_y++;
    }
    
    scroll();
    update_cursor();
}

char get_ascii_char(uint8_t scancode)
{
    if (scancode & 0x80)
    {
        // Key release
        scancode &= 0x7F;
        if (scancode == 0x2A || scancode == 0x36)
        { // Left or right shift
            shift_pressed = false;
        }
        return 0;
    }
    
    // Handle special keys
    switch(scancode)
    {
        case 0x2A: // Left shift
        case 0x36: // Right shift
            shift_pressed = true;
            return 0;
        case 0x3A: // Caps lock
            caps_lock = !caps_lock;
            return 0;
    }
    
    // Regular key press
    if (scancode >= sizeof(ascii_low))
    {
        return 0;
    }
    
    char c = shift_pressed ? ascii_high[scancode] : ascii_low[scancode];
    
    // Apply caps lock for letters
    if (caps_lock && c >= 'a' && c <= 'z')
    {
        c -= 32;
    }
    
    return c;
}

void keyboard_handler_main(void)
{
    uint8_t scancode = inb(KEYBOARD_DATA_PORT);

    char ascii = get_ascii_char(scancode);

    if (ascii)
    {
        putchar(ascii);
    }

    outb(0x20, 0x20);
}

void init_keyboard(void)
{
    // Set the gate in the IDT
    idt_set_gate(33, (uint32_t)keyboard_handler, KERNEL_CODE_SEGMENT, 0x8E);

    // Clear the screen initially
    for (int i = 0; i < VGA_WIDTH * VGA_HEIGHT; i++)
    {
        VIDEO_MEMORY[i] = (uint16_t)' ' | (uint16_t)(0x07 << 8);
    }
    
    // Initialize cursor position
    cursor_x = 0;
    cursor_y = 0;
    update_cursor();
}