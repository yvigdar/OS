#ifndef INTERRUPT_HANDLER_H
#define INTERRUPT_HANDLER_H

#include "../logger.h"
#include "../permhlt.h"
#include "../drivers/keyboard.h"
#include "syscall.h"

struct CPUState {
    unsigned int ebp;
    unsigned int edi;
    unsigned int esi;
    unsigned int edx;
    unsigned int ecx;
    unsigned int ebx;
    unsigned int eax;
} __attribute__((packed));

struct StackState {
    unsigned int interrupt;
    unsigned int error_code;
    unsigned int eip;
    unsigned int cs;
    unsigned int eflags;
} __attribute__((packed));


void __attribute__((cdecl)) interruptHandler(struct CPUState* cpu, struct StackState* stack);

#endif
