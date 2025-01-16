#ifndef KHEAP_H
#define KHEAP_H

#include "types.h"
#include "virtual_memory.h"

// Size definitions
#define KHEAP_START         0xC0000000
#define KHEAP_INITIAL_SIZE  0x100000
#define KHEAP_MAX_SIZE      0x1000000
#define KHEAP_MIN_SIZE      0x1000

// Block header magic
#define KHEAP_MAGIC        0x123890AB

// Memory block header
typedef struct block_header {
    uint32_t magic;          // Magic number for validation
    uint32_t size;           // Size of the block (including header)
    uint8_t is_free;         // 1 if block is free, 0 if used
    struct block_header* prev;    // Previous block in list
    struct block_header* next;    // Next block in list
} block_header_t;

// Heap control structure
typedef struct {
    uint32_t start_address;      // Start of heap area
    uint32_t end_address;        // End of heap area
    uint32_t max_address;        // Maximum heap size
    uint8_t supervisor;          // Kernel only or user accessible
    uint8_t readonly;           // Read only if set
    block_header_t* first_block; // First block in the heap
} heap_t;

// Function declarations
void init_kheap(void);
void* kmalloc(uint32_t size);
void* kmalloc_aligned(uint32_t size);
void* kmalloc_phys(uint32_t size, uint32_t* phys);
void kfree(void* ptr);
void* krealloc(void* ptr, uint32_t size);

// Helper functions
uint32_t kheap_get_used_size(void);
uint32_t kheap_get_free_size(void);

#endif