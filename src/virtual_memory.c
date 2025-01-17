#include "virtual_memory.h"

// Kernel's page directory
static page_dir_entry_t* kernel_page_directory;
// Current page directory
static page_dir_entry_t* current_page_directory;

// Function to create a new page table
static page_table_entry_t* create_page_table(void) {
    void* table_frame = allocate_frame();
    if (!table_frame) return NULL;

    page_table_entry_t* table = (page_table_entry_t*)table_frame;
    for (int i = 0; i < PAGE_TABLE_SIZE; i++) {
        table[i].present = 0;
        table[i].writable = 0;
        table[i].user = 0;
        table[i].frame = 0;
    }
    return table;
}

void init_virtual_memory(void) {
    // Allocate frame for page directory
    kernel_page_directory = (page_dir_entry_t*)allocate_frame();
    if (!kernel_page_directory) return;

    // Clear page directory
    for (int i = 0; i < PAGE_DIR_SIZE; i++) {
        kernel_page_directory[i].present = 0;
        kernel_page_directory[i].writable = 0;
        kernel_page_directory[i].user = 0;
        kernel_page_directory[i].frame = 0;
    }

    // Identity map first 4MB of memory (kernel space)
    for (uint32_t addr = 0; addr < 0x400000; addr += PAGE_SIZE) {
        vmm_map_page((void*)addr, (void*)addr, PAGE_PRESENT | PAGE_WRITE);
    }

    // Set current page directory
    current_page_directory = kernel_page_directory;

    // Enable paging
    vmm_switch_page_directory((uint32_t)kernel_page_directory);
    enable_paging((uint32_t)kernel_page_directory);
}

void* vmm_alloc_page(void) {
    // Find a free virtual address (simple implementation)
    static uint32_t next_free_page = 0x400000; // Start after identity mapped area

    void* physical_addr = allocate_frame();
    if (!physical_addr) return NULL;

    if (!vmm_map_page(physical_addr, (void*)next_free_page, PAGE_PRESENT | PAGE_WRITE)) {
        free_frame(physical_addr);
        return NULL;
    }

    void* virtual_addr = (void*)next_free_page;
    next_free_page += PAGE_SIZE;
    return virtual_addr;
}

void vmm_free_page(void* virtual_addr) {
    uint32_t pd_index = PAGE_DIR_INDEX((uint32_t)virtual_addr);
    uint32_t pt_index = PAGE_TABLE_INDEX((uint32_t)virtual_addr);

    if (!current_page_directory[pd_index].present) return;

    page_table_entry_t* table = (page_table_entry_t*)(current_page_directory[pd_index].frame << 12);
    if (!table[pt_index].present) return;

    void* physical_addr = (void*)(table[pt_index].frame << 12);
    free_frame(physical_addr);

    table[pt_index].present = 0;
    invalidate_page((uint32_t)virtual_addr);
}

bool vmm_map_page(void* physical_addr, void* virtual_addr, uint32_t flags) {
    uint32_t pd_index = PAGE_DIR_INDEX((uint32_t)virtual_addr);
    uint32_t pt_index = PAGE_TABLE_INDEX((uint32_t)virtual_addr);

    // Check if page table exists
    if (!current_page_directory[pd_index].present) {
        // Create new page table
        page_table_entry_t* new_table = create_page_table();
        if (!new_table) return false;

        current_page_directory[pd_index].present = 1;
        current_page_directory[pd_index].writable = 1;
        current_page_directory[pd_index].frame = (uint32_t)new_table >> 12;
    }

    // Get page table
    page_table_entry_t* table = (page_table_entry_t*)(current_page_directory[pd_index].frame << 12);

    // Map the page
    table[pt_index].present = flags & PAGE_PRESENT;
    table[pt_index].writable = (flags & PAGE_WRITE) >> 1;
    table[pt_index].user = (flags & PAGE_USER) >> 2;
    table[pt_index].frame = (uint32_t)physical_addr >> 12;

    invalidate_page((uint32_t)virtual_addr);
    return true;
}

void* vmm_get_physical_addr(void* virtual_addr) {
    uint32_t pd_index = PAGE_DIR_INDEX((uint32_t)virtual_addr);
    uint32_t pt_index = PAGE_TABLE_INDEX((uint32_t)virtual_addr);
    uint32_t offset = PAGE_OFFSET((uint32_t)virtual_addr);

    if (!current_page_directory[pd_index].present) return NULL;

    page_table_entry_t* table = (page_table_entry_t*)(current_page_directory[pd_index].frame << 12);
    if (!table[pt_index].present) return NULL;

    return (void*)((table[pt_index].frame << 12) | offset);
}

void vmm_switch_page_directory(uint32_t page_dir_addr) {
    current_page_directory = (page_dir_entry_t*)page_dir_addr;
    asm volatile("mov %0, %%cr3" : : "r"(page_dir_addr));
}