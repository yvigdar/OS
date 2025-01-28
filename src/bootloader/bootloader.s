[org 0x7c00]    ; Load the binary into 0x7c00
[bits 16]       ; 16-bit mode - real mode

jmp start

align 4
KERNEL_OFFSET equ 0x001000
KERNEL_SECTORS equ 40

; GDT segments
align 4
CODE_SEG equ 0x08
DATA_SEG equ 0x10

; Save boot drive
align 4
BOOT_DRIVE db 0

; Small temp stack
align 4
resb 16
bootloader_stack:

; GDT
gdt_start:
    ; Null descriptor
    dd 0x0
    dd 0x0

    ; Code segment descriptor
    dw 0xFFFF       ; Limit
    dw 0x0          ; Base
    db 0x0          ; Base
    db 10011010b    ; Access
    db 11001111b    ; 4k pages, 32-bit protected mode + limit
    db 0x0          ; Base

    ; Data segment descriptor
    dw 0xFFFF       ; Limit
    dw 0x0          ; Base
    db 0x0          ; Base
    db 10010010b    ; Access
    db 11001111b    ; Granularity
    db 0x0          ; Base
gdt_end:

gdt_descriptor:
    dw gdt_end - gdt_start - 1 ; GDT size
    dd gdt_start               ; GDT address

; Function to load the kernel from the disk
load_kernel:
    mov ah, 0x02    ; BIOS read sector function
    mov al, KERNEL_SECTORS
    mov ch, 0       ; Cylinder 0
    mov cl, 2       ; Start from sector 2 (sector 1 is bootloader)
    mov dh, 0       ; Head 0
    mov dl, [BOOT_DRIVE]
    mov bx, KERNEL_OFFSET
    int 0x13
    jc error
    
    ret

error:
    hlt
    jmp $ - 1


; Enable A20 line
enable_a20:
    ; Fast A20 method
    in al, 0x92
    or al, 2
    out 0x92, al
    ret

; Switch to protected mode
switch_to_pm:
    cli         ; Disable interrupts
    lgdt [gdt_descriptor]
    
    mov eax, cr0
    or eax, 0x1     ; Set protected mode bit
    mov cr0, eax

    jmp CODE_SEG:init_pm    ; Jump to 32-bit code

[bits 32]
init_pm:

    ; Setting all segment permissions
    mov ax, DATA_SEG
    mov ds, ax
    mov ss, ax
    mov es, ax
    mov fs, ax
    mov gs, ax

    jmp KERNEL_OFFSET

[bits 16]
start:
    mov [BOOT_DRIVE], dl    ; Store boot drive number
    
    cli
    cld
    
    mov eax, bootloader_stack
    mov esp, eax

    call load_kernel
    call enable_a20
    call switch_to_pm

    cli
    hlt
    jmp $


times 510-($-$$) db 0
dw 0xAA55
