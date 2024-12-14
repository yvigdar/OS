[BITS 32]
[global start]
[extern kmain]        ; kmain in the kernel.c file

section .text
start:
    ; Set up segment registers
    mov ax, 0x10      ; Data segment selector
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax        ; Stack segment

    ; Set up stack properly
    mov esp, stack_space
    
    ; Try to call kmain
    call kmain
    
    cli               ; Disable interrupts before halt
    hlt               ; Halt the CPU
    jmp $             ; Infinite loop in case of interrupt wake

section .bss
    align 4          ; Align stack to 4-byte boundary
    resb 8192        ; 8KB for stack
stack_space: