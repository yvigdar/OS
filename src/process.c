#include "process.h"
#include "kheap.h"

// Global process management variables
static process_t* current_process = NULL;
static process_t* ready_queue = NULL;
static uint32_t next_pid = 1;

// Initialize the process manager
void init_process_manager(void) {
    current_process = NULL;
    ready_queue = NULL;
    next_pid = 1;
}

// Helper function to create a new process structure
static process_t* alloc_process(void) {
    process_t* process = (process_t*)kmalloc(sizeof(process_t));
    if (!process) return NULL;

    // Allocate kernel stack
    void* stack = kmalloc(PROCESS_STACK_SIZE);
    if (!stack) {
        kfree(process);
        return NULL;
    }

    process->stack_base = (uint32_t)stack;
    process->stack_size = PROCESS_STACK_SIZE;
    process->next = NULL;

    return process;
}

// Create a new process
process_t* create_process(void* entry_point) {
    process_t* new_process = alloc_process();
    if (!new_process) return NULL;

    // Initialize process ID and state
    new_process->pid = next_pid++;
    new_process->state = PROCESS_STATE_NEW;

    // Create new page directory for the process
    page_dir_entry_t* page_dir = (page_dir_entry_t*)kmalloc_aligned(PAGE_SIZE);
    if (!page_dir) {
        kfree((void*)new_process->stack_base);
        kfree(new_process);
        return NULL;
    }

    // Copy kernel page directory entries (for shared kernel space)
    for (int i = 768; i < PAGE_DIR_SIZE; i++) {
        page_dir[i] = kernel_page_directory[i];
    }

    new_process->page_dir = page_dir;

    // Initialize process context
    new_process->context.eip = (uint32_t)entry_point;
    new_process->context.esp = new_process->stack_base + PROCESS_STACK_SIZE;
    new_process->context.ebp = new_process->context.esp;
    new_process->context.eflags = 0x202;  // IF flag set
    new_process->context.cr3 = (uint32_t)page_dir;

    // Add to ready queue
    if (!ready_queue) {
        ready_queue = new_process;
    }
    else {
        process_t* temp = ready_queue;
        while (temp->next) {
            temp = temp->next;
        }
        temp->next = new_process;
    }

    new_process->state = PROCESS_STATE_READY;
    return new_process;
}

// Terminate a process
void terminate_process(process_t* process) {
    if (!process) return;

    // Remove from ready queue
    if (ready_queue == process) {
        ready_queue = process->next;
    }
    else {
        process_t* temp = ready_queue;
        while (temp && temp->next != process) {
            temp = temp->next;
        }
        if (temp) {
            temp->next = process->next;
        }
    }

    // Free resources
    kfree((void*)process->stack_base);
    kfree(process->page_dir);
    process->state = PROCESS_STATE_TERMINATED;

    // If terminating current process, schedule next
    if (current_process == process) {
        current_process = NULL;
        schedule();
    }

    kfree(process);
}

// Simple round-robin scheduler
void schedule(void) {
    if (!ready_queue) return;

    if (!current_process) {
        // First process to run
        current_process = ready_queue;
    }
    else {
        // Move current process to end of ready queue
        if (current_process->state == PROCESS_STATE_RUNNING) {
            current_process->state = PROCESS_STATE_READY;
        }

        // Select next process
        if (current_process->next) {
            current_process = current_process->next;
        }
        else {
            current_process = ready_queue;
        }
    }

    current_process->state = PROCESS_STATE_RUNNING;
    switch_to_process(current_process);
}

// Switch to a specific process
void switch_to_process(process_t* next) {
    if (!next || next == current_process) return;

    process_t* prev = current_process;
    current_process = next;

    // Switch page directory
    vmm_switch_page_directory(next->context.cr3);

    // Perform context switch
    if (prev) {
        context_switch(&prev->context, &next->context);
    }
    else {
        // First process, no previous context
        context_switch(NULL, &next->context);
    }
}