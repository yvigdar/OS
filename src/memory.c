#include "memory.h"

// Our bitmap to track frame usage - each bit represents one frame
static uint8_t frame_bitmap[BITMAP_SIZE];

// Helper functions for bitmap operations
static void set_frame(uint32_t frame_num)
{
    uint32_t byte = frame_num / 8;
    uint8_t bit = frame_num % 8;
    frame_bitmap[byte] |= (1 << bit);
}

static void clear_frame(uint32_t frame_num)
{
    uint32_t byte = frame_num / 8;
    uint8_t bit = frame_num % 8;
    frame_bitmap[byte] &= ~(1 << bit);
}

static uint8_t test_frame(uint32_t frame_num)
{
    uint32_t byte = frame_num / 8;
    uint8_t bit = frame_num % 8;
    return frame_bitmap[byte] & (1 << bit);
}

// Initialize our memory manager
void init_memory_manager(void)
{
    // Mark all frames as free initially
    for (uint32_t i = 0; i < BITMAP_SIZE; i++)
    {
        frame_bitmap[i] = 0;
    }
    
    // Reserve first 1MB for kernel and important system data
    for (uint32_t i = 0; i < 256; i++)
    {  // 256 frames = 1MB
        set_frame(i);
    }
}

// Find and allocate a free frame
void* allocate_frame(void)
{
    for (uint32_t frame = 0; frame < NUM_FRAMES; frame++)
    {
        if (!test_frame(frame))
        {
            set_frame(frame);
            return (void*)(frame * FRAME_SIZE);
        }
    }
    return NULL;  // No free frames available
}

// Mark a frame as free
void free_frame(void* frame_addr)
{
    uint32_t frame = (uint32_t)frame_addr / FRAME_SIZE;
    clear_frame(frame);
}

// Count number of free frames
uint32_t get_free_frames_count(void)
{
    uint32_t count = 0;
    for (uint32_t frame = 0; frame < NUM_FRAMES; frame++)
    {
        if (!test_frame(frame))
        {
            count++;
        }
    }
    return count;
}