#ifndef PROCESS_H
#define PROCESS_H

#include "types.h"
#include "virtual_memory.h"

// Process states
typedef enum {
    PROCESS_STATE_NEW = 0,
    PROCESS_STATE_READY,
    PROCESS_STATE_RUNNING,
    PROCESS_STATE_BLOCKED,
    PROCESS_STATE_TERMINATED
} process_state_t;

// Process context structure
typedef struct {
    uint32_t eax, ebx, ecx, edx;    // General purpose registers
    uint32_t esp, ebp;              // Stack registers
    uint32_t esi, edi;              // Index registers
    uint32_t eip;                   // Instruction pointer
    uint32_t eflags;                // CPU flags
    uint32_t cr3;                   // Page directory base
} process_context_t;

// Process Control Block (PCB)
typedef struct process {
    uint32_t pid;                   // Process ID
    process_state_t state;          // Current state
    process_context_t context;      // CPU context
    page_dir_entry_t* page_dir;     // Process page directory
    uint32_t stack_base;            // Base of kernel stack
    uint32_t stack_size;            // Size of kernel stack
    struct process* next;           // Next process in queue
} process_t;

// Process management functions
void init_process_manager(void);
process_t* create_process(void* entry_point);
void terminate_process(process_t* process);
void schedule(void);
void switch_to_process(process_t* process);

// External assembly functions
extern void context_switch(process_context_t* old_context, process_context_t* new_context);

// Constants
#define PROCESS_STACK_SIZE 8192     // 8KB stack size
#define MAX_PROCESSES 64            // Maximum number of processes

#endif