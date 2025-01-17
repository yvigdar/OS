#include "kheap.h"

static heap_t kernel_heap;

// Helper function to find a free block
static block_header_t* find_free_block(uint32_t size) {
    block_header_t* current = kernel_heap.first_block;
    while (current) {
        if (current->is_free && current->size >= size)
            return current;
        current = current->next;
    }
    return NULL;
}

// Helper function to split a block if it's too large
static void split_block(block_header_t* block, uint32_t size) {
    // Minimum size to split
    if (block->size - size <= sizeof(block_header_t) + 4)
        return;

    block_header_t* new_block = (block_header_t*)((uint32_t)block + size);
    new_block->magic = KHEAP_MAGIC;
    new_block->size = block->size - size;
    new_block->is_free = 1;
    new_block->prev = block;
    new_block->next = block->next;

    if (block->next)
        block->next->prev = new_block;

    block->next = new_block;
    block->size = size;
}

// Helper function to merge free blocks
static void merge_free_blocks(block_header_t* block) {
    if (block->next && block->next->is_free) {
        block->size += block->next->size;
        block->next = block->next->next;
        if (block->next)
            block->next->prev = block;
    }

    if (block->prev && block->prev->is_free) {
        block->prev->size += block->size;
        block->prev->next = block->next;
        if (block->next)
            block->next->prev = block->prev;
        block = block->prev;
    }
}

// Initialize kernel heap
void init_kheap(void) {
    // Map initial heap pages
    for (uint32_t addr = KHEAP_START;
        addr < KHEAP_START + KHEAP_INITIAL_SIZE;
        addr += PAGE_SIZE) {
        void* page = vmm_alloc_page();
        vmm_map_page(page, (void*)addr, PAGE_PRESENT | PAGE_WRITE);
    }

    // Initialize heap control structure
    kernel_heap.start_address = KHEAP_START;
    kernel_heap.end_address = KHEAP_START + KHEAP_INITIAL_SIZE;
    kernel_heap.max_address = KHEAP_START + KHEAP_MAX_SIZE;
    kernel_heap.supervisor = 1;
    kernel_heap.readonly = 0;

    // Create initial free block
    kernel_heap.first_block = (block_header_t*)KHEAP_START;
    kernel_heap.first_block->magic = KHEAP_MAGIC;
    kernel_heap.first_block->size = KHEAP_INITIAL_SIZE - sizeof(block_header_t);
    kernel_heap.first_block->is_free = 1;
    kernel_heap.first_block->prev = NULL;
    kernel_heap.first_block->next = NULL;
}

void* kmalloc(uint32_t size) {
    if (size == 0) return NULL;

    // Add header size to allocation
    uint32_t total_size = size + sizeof(block_header_t);

    // Align to 4 bytes
    if (total_size % 4 != 0)
        total_size += 4 - (total_size % 4);

    // Find a free block
    block_header_t* block = find_free_block(total_size);

    if (!block) {
        // TODO: Expand heap if needed
        return NULL;
    }

    // Split block if too large
    split_block(block, total_size);

    // Mark block as used
    block->is_free = 0;

    // Return pointer to usable memory
    return (void*)((uint32_t)block + sizeof(block_header_t));
}

void* kmalloc_aligned(uint32_t size) {
    // Allocate with extra space for alignment
    void* addr = kmalloc(size + PAGE_SIZE);
    if (!addr) return NULL;

    uint32_t aligned_addr = ((uint32_t)addr + PAGE_SIZE - 1) & ~(PAGE_SIZE - 1);
    return (void*)aligned_addr;
}

void* kmalloc_phys(uint32_t size, uint32_t* phys) {
    void* addr = kmalloc(size);
    if (addr) {
        *phys = (uint32_t)vmm_get_physical_addr(addr);
    }
    return addr;
}

void kfree(void* ptr) {
    if (!ptr) return;

    // Get block header
    block_header_t* block = (block_header_t*)((uint32_t)ptr - sizeof(block_header_t));

    // Verify magic number
    if (block->magic != KHEAP_MAGIC) {
        // Memory corruption detected
        return;
    }

    // Mark block as free
    block->is_free = 1;

    // Merge with adjacent free blocks
    merge_free_blocks(block);
}

void* krealloc(void* ptr, uint32_t size) {
    if (!ptr) return kmalloc(size);
    if (size == 0) {
        kfree(ptr);
        return NULL;
    }

    block_header_t* block = (block_header_t*)((uint32_t)ptr - sizeof(block_header_t));
    if (block->magic != KHEAP_MAGIC) return NULL;

    // If new size fits in current block
    if (block->size >= size + sizeof(block_header_t)) {
        split_block(block, size + sizeof(block_header_t));
        return ptr;
    }

    // Allocate new block
    void* new_ptr = kmalloc(size);
    if (!new_ptr) return NULL;

    // Copy old data
    uint32_t copy_size = block->size - sizeof(block_header_t);
    if (size < copy_size) copy_size = size;
    for (uint32_t i = 0; i < copy_size; i++) {
        ((uint8_t*)new_ptr)[i] = ((uint8_t*)ptr)[i];
    }

    // Free old block
    kfree(ptr);
    return new_ptr;
}

uint32_t kheap_get_used_size(void) {
    uint32_t used = 0;
    block_header_t* current = kernel_heap.first_block;
    while (current) {
        if (!current->is_free)
            used += current->size;
        current = current->next;
    }
    return used;
}

uint32_t kheap_get_free_size(void) {
    uint32_t free = 0;
    block_header_t* current = kernel_heap.first_block;
    while (current) {
        if (current->is_free)
            free += current->size;
        current = current->next;
    }
    return free;
}