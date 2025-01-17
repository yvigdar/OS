#ifndef VIRTUAL_MEMORY_H
#define VIRTUAL_MEMORY_H

#include "types.h"
#include "memory.h"

// Page directory/table entry flags
#define PAGE_PRESENT    0x1
#define PAGE_WRITE     0x2
#define PAGE_USER      0x4
#define PAGE_ACCESSED  0x20
#define PAGE_DIRTY     0x40

// Page size is 4KB
#define PAGE_SIZE      4096
#define PAGE_DIR_SIZE  1024
#define PAGE_TABLE_SIZE 1024

// Helper macros for address manipulation
#define PAGE_DIR_INDEX(x)   ((x) >> 22)
#define PAGE_TABLE_INDEX(x) (((x) >> 12) & 0x3FF)
#define PAGE_FRAME_ADDR(x)  ((x) & ~0xFFF)
#define PAGE_OFFSET(x)      ((x) & 0xFFF)

// Page directory entry structure
typedef struct {
    uint32_t present    : 1;
    uint32_t writable   : 1;
    uint32_t user      : 1;
    uint32_t pwt       : 1;
    uint32_t pcd       : 1;
    uint32_t accessed  : 1;
    uint32_t reserved  : 1;
    uint32_t page_size : 1;
    uint32_t global    : 1;
    uint32_t available : 3;
    uint32_t frame     : 20;
} __attribute__((packed)) page_dir_entry_t;

// Page table entry structure
typedef struct {
    uint32_t present    : 1;
    uint32_t writable   : 1;
    uint32_t user      : 1;
    uint32_t pwt       : 1;
    uint32_t pcd       : 1;
    uint32_t accessed  : 1;
    uint32_t dirty     : 1;
    uint32_t pat       : 1;
    uint32_t global    : 1;
    uint32_t available : 3;
    uint32_t frame     : 20;
} __attribute__((packed)) page_table_entry_t;

// Function declarations
void init_virtual_memory(void);
void* vmm_alloc_page(void);
void vmm_free_page(void* virtual_addr);
bool vmm_map_page(void* physical_addr, void* virtual_addr, uint32_t flags);
void* vmm_get_physical_addr(void* virtual_addr);
void vmm_switch_page_directory(uint32_t page_dir_addr);

// Assembly function declarations
extern void enable_paging(uint32_t page_directory);
extern void invalidate_page(uint32_t addr);

#endif