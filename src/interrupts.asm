[BITS 32]
[GLOBAL isr0]
[GLOBAL interrupt_default]
[GLOBAL keyboard_handler]
[EXTERN keyboard_handler_main]
[GLOBAL isr14]
[GLOBAL timer_handler]
[EXTERN timer_handler_main]

; Default interrupts
interrupt_default:
    iret

; Division by zero exception
isr0:
    cli
    pusha
    mov eax, 0xB8000    ; Video memory
    mov byte [eax], 'D'
    mov byte [eax+1], 0x0F
    mov byte [eax+2], 'E'
    mov byte [eax+3], 0x0F
    mov byte [eax+4], 'V'
    mov byte [eax+5], 0x0F
    mov byte [eax+6], ' '
    mov byte [eax+7], 0x0F
    mov byte [eax+8], 'B'
    mov byte [eax+9], 0x0F
    mov byte [eax+10], 'Y'
    mov byte [eax+11], 0x0F
    mov byte [eax+12], ' '
    mov byte [eax+13], 0x0F
    mov byte [eax+14], '0'
    mov byte [eax+15], 0x0F

    popa
    sti
    iret

; Keyboard handler
keyboard_handler:
    pushad
    cld
    call keyboard_handler_main
    popad
    iret


isr14:
    push dword [esp]    ; Push error code
    push dword 14       ; Push interrupt number
    pusha              ; Push general purpose registers
    push ds
    push es
    push fs
    push gs
    
    mov ax, 0x10       ; Load kernel data segment
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    
    call page_fault_handler
    
    pop gs
    pop fs
    pop es
    pop ds
    popa
    add esp, 8         ; Clean up error code and interrupt number
    iret

timer_handler:
    pushad
    cld
    call timer_handler_main
    popad
    iret