[bits 32]
extern kmain

section .text.start
global start
start:
    ; Setup the stack for C
    lea esp, [kernel_stack + KERNEL_STACK_SIZE]

    ; Call the C main function
    call kmain

    ; Loop until infinity
    cli
    hlt 
    jmp $

section .data
KERNEL_STACK_SIZE equ 4096

section .bss
align 4
kernel_stack:
    resb KERNEL_STACK_SIZE

