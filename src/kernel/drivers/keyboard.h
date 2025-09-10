#ifndef KEYBOARD_H
#define KEYBOARD_H

#include "../interrupts/pic.h"
#include "../io.h"
#include "framebuffer.h"
#include "../logger.h"
#include "../string.h"
#include "../types.h"

// Keyboard I/O ports
#define KEYBOARD_DATA_PORT  0x60  // Port to read keyboard data
#define KEYBOARD_STATUS_PORT 0x64 // Port to check keyboard status

// Modifier key bit masks
#define KEY_MOD_SHIFT  0x01 // Shift key modifier
#define KEY_MOD_CAPS   0x02 // Caps Lock modifier

// Boolean type definition
typedef BOOL bool_t;

// Enumeration for keyboard scan codes
typedef enum {
    KEY_ESCAPE = 0x01, KEY_1 = 0x02, KEY_2, KEY_3, KEY_4, KEY_5, KEY_6, KEY_7, KEY_8, KEY_9, KEY_0,
    KEY_MINUS = 0x0C, KEY_EQUALS, KEY_BACKSPACE, KEY_TAB, // Special keys
    KEY_Q = 0x10, KEY_W, KEY_E, KEY_R, KEY_T,
    KEY_Y, KEY_U, KEY_I, KEY_O, KEY_P,
    KEY_ENTER = 0x1C, // Enter key
    KEY_A = 0x1E, KEY_S, KEY_D, KEY_F, KEY_G,
    KEY_H, KEY_J, KEY_K, KEY_L,
    KEY_LSHIFT = 0x2A, // Left Shift key
    KEY_Z = 0x2C, KEY_X, KEY_C, KEY_V, KEY_B, KEY_N,
    KEY_M,
    KEY_RSHIFT = 0x36, // Right Shift key
    KEY_SPACE = 0x39, // Spacebar
    KEY_CAPSLOCK = 0x3A, // Caps Lock key
    KEY_RELEASED = 0x80 // Flag to indicate key release event
} ScanCode;

// Structure representing a key event
typedef struct {
    ScanCode scanCode; // The scan code of the key
    char ascii; // Corresponding ASCII character (if applicable)
    unsigned char modifiers; // Modifier keys state (Shift, Caps Lock, etc.)
    bool_t released; // Indicates if the key was released
} KeyEvent;

// Function prototypes for keyboard handling
void keyboardInitialize(void); // Initialize the keyboard driver
bool_t keyboardGetEvent(KeyEvent* event); // Retrieve a key event from the buffer
bool_t keyboardIsKeyPressed(ScanCode scanCode); // Check if a key is currently pressed
unsigned char keyboardGetModifiers(void); // Get the current state of modifier keys
bool_t keyboardIsCapsLockOn(void); // Check if Caps Lock is enabled
void keyboardHandleInterrupt(void);

#endif
