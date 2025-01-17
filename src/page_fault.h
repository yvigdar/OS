#ifndef PAGE_FAULT_H
#define PAGE_FAULT_H

#include "types.h"
#include "virtual_memory.h"

// Page fault error codes
#define PF_PRESENT     0x1    // Page fault caused by page protection violation
#define PF_WRITE       0x2    // Page fault caused by write operation
#define PF_USER        0x4    // Page fault occurred in user mode
#define PF_RESERVED    0x8    // Page fault caused by reserved bits
#define PF_INST        0x10   // Page fault caused by instruction fetch

// Register structure for interrupt handlers
typedef struct {
    uint32_t edi, esi, ebp, esp;
    uint32_t ebx, edx, ecx, eax;
    uint32_t int_no, err_code;
    uint32_t eip, cs, eflags, useresp, ss;
} registers_t;

void page_fault_handler(registers_t* regs);

#endif