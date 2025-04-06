#include "keyboard.h"

#define KEYBOARD_BUFFER_SIZE 32 // Size of the keyboard event buffer

// Structure to maintain keyboard state
static struct {
    bool_t keyStates[128]; // Tracks key press states
    unsigned char modifiers; // Modifier keys (Shift, Ctrl, etc.)
    bool_t capsLockOn; // Tracks Caps Lock state
    KeyEvent buffer[KEYBOARD_BUFFER_SIZE]; // Circular buffer for key events
    unsigned int bufferHead, bufferTail; // Indices for buffer management
} keyboardState = { 0 };

// ASCII mapping for scan codes without Shift (regular)
static const char scanCodeToAscii[] = {
    0, 0, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', '\b',
    '\t', 'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', '\n',
    0, 'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'', '`',
    0, '\\', 'z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '/', 0, '*', 0, ' '
};

// ASCII mapping for scan codes with Shift
static const char scanCodeToAsciiShift[] = {
    0, 0, '!', '@', '#', '$', '%', '^', '&', '*', '(', ')', '_', '+', '\b',
    '\t', 'Q', 'W', 'E', 'R', 'T', 'Y', 'U', 'I', 'O', 'P', '{', '}', '\n',
    0, 'A', 'S', 'D', 'F', 'G', 'H', 'J', 'K', 'L', ':', '"', '~',
    0, '|', 'Z', 'X', 'C', 'V', 'B', 'N', 'M', '<', '>', '?', 0, '*', 0, ' '
};

static bool_t isAlphaKey(ScanCode key) {
    return (key >= KEY_Q && key <= KEY_P) || // Q-P range (top row)
    (key >= KEY_A && key <= KEY_L) || // A-L range (middle row)
    (key >= KEY_Z && key <= KEY_M);   // Z-M range (bottom row, reversed in scan code)
}

// Reads the keyboard status port
static inline unsigned char keyboardReadStatus(void)
{
    return inb(KEYBOARD_STATUS_PORT);
}
// Reads the keyboard data port
static inline unsigned char keyboardReadData(void)
{
    return inb(KEYBOARD_DATA_PORT);
}

// Updates modifier keys (Shift, Caps Lock)
static void updateModifiers(ScanCode key, bool_t released)
{
    if (key == KEY_LSHIFT || key == KEY_RSHIFT)
        keyboardState.modifiers = released ? keyboardState.modifiers & ~KEY_MOD_SHIFT : keyboardState.modifiers | KEY_MOD_SHIFT;
    else if (key == KEY_CAPSLOCK && !released)
        keyboardState.capsLockOn = !keyboardState.capsLockOn;
}

// Pushes a key event into the circular buffer
static void keyboardBufferPush(KeyEvent* event)
{
    unsigned int nextHead = (keyboardState.bufferHead + 1) % KEYBOARD_BUFFER_SIZE;
    if (nextHead != keyboardState.bufferTail) // Ensure buffer is not full
    {
        keyboardState.buffer[keyboardState.bufferHead] = *event;
        keyboardState.bufferHead = nextHead;
    }
}

// Handles keyboard interrupt (key press/release)
void keyboardHandleInterrupt(void)
{
    if (!(keyboardReadStatus() & 0x01))
        return; // No data available

    unsigned char scanCode = keyboardReadData(); // Read scan code
    bool_t released = scanCode & KEY_RELEASED; // Determine if key was released
    ScanCode key = scanCode & ~KEY_RELEASED; // Extract actual key code
    keyboardState.keyStates[key] = !released; // Update key state
    updateModifiers(key, released); // Update modifier keys

    KeyEvent event = { key, 0, keyboardState.modifiers, released };
    if (!released && key < sizeof(scanCodeToAscii)) // Process only key presses
    {
        bool_t shift = (keyboardState.modifiers & KEY_MOD_SHIFT) != 0;
        bool_t caps = (keyboardState.capsLockOn && isAlphaKey(key));
        event.ascii = (shift ^ caps) ? scanCodeToAsciiShift[key] : scanCodeToAscii[key]; // Determine ASCII character
    }
    keyboardBufferPush(&event); // Store event in buffer
    picSendEOI(1); // Signal end of interrupt
}

// Initializes the keyboard driver
void keyboardInitialize(void)
{
    keyboardState = (typeof(keyboardState)){ 0 }; // Reset keyboard state
    picSetMask(1, 0); // Unmask keyboard interrupt
    logDebug("Keyboard initialized"); // Log initialization
}

// Retrieves a key event from the buffer
bool_t keyboardGetEvent(KeyEvent* event)
{
    if (keyboardState.bufferHead == keyboardState.bufferTail) // Check if buffer is empty
        return FALSE;
    *event = keyboardState.buffer[keyboardState.bufferTail];
    keyboardState.bufferTail = (keyboardState.bufferTail + 1) % KEYBOARD_BUFFER_SIZE; // Move tail forward
    return TRUE;
}

// Checks if a specific key is currently pressed
bool_t keyboardIsKeyPressed(ScanCode scanCode)
{
    return keyboardState.keyStates[scanCode & ~KEY_RELEASED];
}

// Retrieves the current state of modifier keys
unsigned char keyboardGetModifiers(void)
{
    return keyboardState.modifiers;
}

// Checks if Caps Lock is active
bool_t keyboardIsCapsLockOn(void)
{
    return keyboardState.capsLockOn;
}
