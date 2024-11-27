[org 0x7c00]    ; Assembler starts at 0x7c00
[bits 16]       ; 16-bit mode - real mode

; Data
jmp start

KERNEL_OFFSET equ 0x1000    ; Memory offset where we'll load the kernel
KERNEL_SECTORS equ 20       ; Number of sectors to read (adjust based on kernel size)

BOOT_MSG db 'Bootloader loaded', 0x0D, 0x0A, 0
PM_MSG db 'Switching to protected mode...', 0x0D, 0x0A, 0
LOAD_MSG db 'Loading kernel', 0x0D, 0x0A, 0
DISK_ERROR_MSG db 'Disk read error!', 0x0D, 0x0A, 0
A20_ERROR_MSG db 'A20 line failed!', 0x0D, 0x0A, 0


print_string:
    push bp
    mov bp, sp
    pusha
    
    mov si, [bp + 4]        ; Get string address from stack
    
.loop:
    lodsb                   ; Load byte from SI into AL and increment SI
    test al, al            ; Check if character is null (0)
    jz .done               ; If zero, we're done
    
    mov ah, 0x0E           ; BIOS teletype output
    mov bh, 0              ; Page number
    mov bl, 0x07           ; Text attribute - light gray on black
    int 0x10               ; Call BIOS video interrupt
    jmp .loop              ; Next character
    
.done:
    popa
    mov sp, bp
    pop bp
    ret 2                  ; Only pop 2 bytes (one parameter)


; GDT (Global Descriptor Table)
gdt_start:
    ; Null descriptor
    dd 0x0
    dd 0x0

    ; Code segment descriptor
    dw 0xFFFF    ; Limit
    dw 0x0       ; Base
    db 0x0       ; Base
    db 10011010b ; Access (present, ring 0, code segment, executable, direction 0, readable)
    db 11001111b ; Granularity (4k pages, 32-bit protected mode) + limit
    db 0x0       ; Base

    ; Data segment descriptor
    dw 0xFFFF    
    dw 0x0       
    db 0x0       
    db 10010010b ; Access (present, ring 0, data segment, writable)
    db 11001111b ; Granularity
    db 0x0       
gdt_end:

gdt_descriptor:
    dw gdt_end - gdt_start - 1  ; GDT size
    dd gdt_start                 ; GDT address


CODE_SEG equ 0x08   ; Offset in GDT
DATA_SEG equ 0x10

; Function to load kernel from disk
load_kernel:
    pusha
    push LOAD_MSG
    call print_string

    mov ah, 0x02    ; BIOS read sector function
    mov al, KERNEL_SECTORS
    mov ch, 0       ; Cylinder 0
    mov cl, 2       ; Start from sector 2 (sector 1 is our bootloader)
    mov dh, 0       ; Head 0
    mov dl, [BOOT_DRIVE]
    mov bx, KERNEL_OFFSET

    int 0x13
    jc disk_error   ; Jump if carry flag set (error)
    
    popa
    ret

disk_error:
    push DISK_ERROR_MSG
    call print_string
    jmp $

; Enable A20 line
enable_a20:
    ; Fast A20 method
    in al, 0x92
    or al, 2
    out 0x92, al
    ret

; Switch to protected mode
switch_to_pm:
    cli                     ; Disable interrupts
    lgdt [gdt_descriptor]   ; Load GDT
    
    mov eax, cr0
    or eax, 0x1            ; Set protected mode bit
    mov cr0, eax
    
    jmp CODE_SEG:init_pm   ; Far jump to 32-bit code

[bits 32]
init_pm:

    ; Setting all segment permissions
    mov ax, DATA_SEG
    mov ds, ax
    mov ss, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    
    mov ebp, 0x90000       ; Update stack location
    mov esp, ebp
    
    jmp KERNEL_OFFSET      ; Jump to kernel code

[bits 16]
start:

    mov [BOOT_DRIVE], dl    ; Store boot drive number

    ; Setup segments and stack
    cli           ; Disable interrupts while changing stack
    xor ax, ax    ; Clear AX
    mov ds, ax    ; Data segment
    mov es, ax    ; Extra segment
    mov ss, ax    ; Stack segment
    mov fs, ax    ; Additional segment
    mov gs, ax    ; Additional segment
    xor bx, bx    ; Clear BX
    xor cx, cx    ; Clear CX
    xor dx, dx    ; Clear DX
    xor si, si    ; Clear SI
    xor di, di    ; Clear DI
    mov sp, 0x7c00
    sti           ; Re-enable interrupts
    cld           ; Clear direction flag


    push BOOT_MSG       ; Print boot message
    call print_string

    call load_kernel    ; Load kernel from disk

    call enable_a20     ; Enable A20 line


    push PM_MSG         ; Print protected mode message
    call print_string

    call switch_to_pm   ; Switch to protected mode


    cli               ; Disable interrupts before halt
    hlt               ; Halt the CPU
    jmp $             ; Infinite loop in case of interrupt wake


BOOT_DRIVE db 0

times 510-($-$$) db 0   ; Padding to 510 bytes
dw 0xAA55               ; Adding last 2 bytes