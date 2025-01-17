#ifndef MEMORY_H
#define MEMORY_H

#include "types.h"

// Define size of a memory frame (4KB)
#define FRAME_SIZE 4096
#define FRAME_ALIGN FRAME_SIZE

// Calculate number of frames (assuming 32MB of memory)
#define MEMORY_SIZE (32 * 1024 * 1024)
#define NUM_FRAMES (MEMORY_SIZE / FRAME_SIZE)

// Number of bits in a byte for our bitmap calculations
#define BITS_PER_BYTE 8
#define BITMAP_SIZE (NUM_FRAMES / BITS_PER_BYTE)

// Memory management functions
void init_memory_manager(void);
void* allocate_frame(void);
void free_frame(void* frame_addr);
uint32_t get_free_frames_count(void);

#endif