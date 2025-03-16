[bits 32]
extern kmain

; Kernel memory allocation info
extern kernel_virtual_start
extern kernel_physical_start
extern kernel_virtual_end
extern kernel_physical_end

section .text.start
global start
start:

    ; Setup the stack for C
    lea esp, [kernel_stack + KERNEL_STACK_SIZE]

    ; Push kernel arguments
    push kernel_physical_end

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

