#include "page_fault.h"

static const char* get_fault_msg(uint32_t err_code) {
    static char msg[256];
    msg[0] = '\0';

    if (!(err_code & PF_PRESENT)) {
        strcat(msg, "Page not present");
    }
    else {
        strcat(msg, "Page protection violation");
    }

    if (err_code & PF_WRITE) {
        strcat(msg, ", Write operation");
    }
    else {
        strcat(msg, ", Read operation");
    }

    if (err_code & PF_USER) {
        strcat(msg, ", User mode");
    }
    else {
        strcat(msg, ", Supervisor mode");
    }

    if (err_code & PF_RESERVED) {
        strcat(msg, ", Reserved bits");
    }

    if (err_code & PF_INST) {
        strcat(msg, ", Instruction fetch");
    }

    return msg;
}

void page_fault_handler(registers_t* regs) {
    uint32_t fault_addr;
    asm volatile("mov %%cr2, %0" : "=r" (fault_addr));

    // Get error details
    const char* fault_msg = get_fault_msg(regs->err_code);

    // Check if it's a kernel heap access that needs expansion
    if (fault_addr >= KHEAP_START && fault_addr < KHEAP_START + KHEAP_MAX_SIZE) {
        // Align fault address to page boundary
        uint32_t page_addr = fault_addr & ~0xFFF;

        // Map a new page
        void* new_page = vmm_alloc_page();
        if (new_page && vmm_map_page(new_page, (void*)page_addr, PAGE_PRESENT | PAGE_WRITE)) {
            return; // Successfully handled the fault
        }
    }

    // If we get here, it's an unhandled page fault
    // Print error message and halt
    char err_msg[512];
    sprintf(err_msg, "Page Fault! ( %s )\nAt address: 0x%x\nInstruction: 0x%x",
        fault_msg, fault_addr, regs->eip);

    // TODO: Add proper kernel panic function
    while (1) {}
}