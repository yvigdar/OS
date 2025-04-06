[org 0x7c00]    ; Load the binary into 0x7c00
[bits 16]       ; 16-bit mode - real mode

jmp start

; Loading the kernel
KERNEL_OFFSET equ 0x100000
KERNEL_SECTORS equ 150     ; Now supporting more than 62 sectors!

dest_ptr dd KERNEL_OFFSET
sectors_left dw KERNEL_SECTORS
current_lba dd 1           ; Start at LBA 1 (LBA 0 is bootloader)

; The temporary buffer until we load the kernel to the kernel offset
%define TEMP_BUFFER 0x7000

; Disk Address Packet structure for LBA addressing
disk_packet:
    db 0x10               ; Size of packet (16 bytes)
    db 0                  ; Reserved (0)
    dw 1                  ; Number of blocks to transfer (1)
    dw TEMP_BUFFER        ; Transfer buffer (offset)
    dw 0                  ; Transfer buffer (segment)
    dd 0                  ; Starting LBA (lower 32-bits)
    dd 0                  ; Starting LBA (upper 32-bits)


; 0x1000 stack memory
%define TEMP_STACK_LOCATION 0x8c00

; GDT segments
CODE_SEG equ 0x08
DATA_SEG equ 0x10

; Initial paging for high half kernel
%define PAGE_DIRECTORY 0x9000
%define PAGE_TABLE1 0x11000
%define PAGE_TABLE2 0x10000

; Memory Map Storage
MEMORY_MAP_BUFFER equ 0x6000 ; Store memory map here
TOTAL_ASSIGNED equ 0x5FFB

; Save boot drive
BOOT_DRIVE db 0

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


; Enable A20 line
enable_a20:
    ; Fast A20 method
    in al, 0x92
    or al, 2
    out 0x92, al
    ret

; enter_unreal_mode:
; This routine briefly jumps into protected mode so we can load flat segment
; descriptors, then clear the PE bit to "freeze" those cached descriptor
; values while returning to real mode.
enter_unreal_mode:
    cli
    lgdt [gdt_descriptor]

    ; Enter protected mode.
    mov  eax, cr0
    or   eax, 1
    mov  cr0, eax

    ; In PM now: load all segment registers with our flat data selector.
    mov  ax, DATA_SEG
    mov  ds, ax
    mov  es, ax
    mov  fs, ax
    mov  gs, ax
    mov  ss, ax

    ; Now drop back to real mode but keep our segment caches.
    mov  eax, cr0
    and  eax, 0xFFFFFFFE ; Disable last bit
    mov  cr0, eax


    mov ax, 0
    mov ds, ax
    mov ss, ax
    mov es, ax
    mov fs, ax
    mov gs, ax

    ; Far jump forces the CPU to flush its pipeline and use our cached 32-bit limits.
    jmp 0x0000:unreal_mode_entry

unreal_mode_entry:
    ret


; detect_memory:
; Uses INT 0x15, E820 to get the memory map and calculate total available memory.
detect_memory:
    pusha
    mov edi, MEMORY_MAP_BUFFER   ; Store memory map here
    xor ebx, ebx                 ; EBX must be 0 on first call
    xor esi, esi
    mov edx, 0x534D4150          ; 'SMAP' signature

memory_loop:
    mov eax, 0xE820
    mov ecx, 24                  ; Memory entry size
    int 0x15

    jc memory_done                ; Stop on error
    cmp eax, 0x534D4150           ; Ensure BIOS returns 'SMAP'
    jne memory_done

    inc esi

    add edi, 24                    ; Move to next memory entry
    test ebx, ebx                  ; EBX = 0 when done
    jnz memory_loop

memory_done:
    mov [TOTAL_ASSIGNED], esi
    popa
    ret

; Optimized copy_sector
copy_sector:
    xor ecx, ecx
    mov edi, [dest_ptr]

copy_loop:
    cmp ecx, 512
    jge copy_end
    mov esi, TEMP_BUFFER
    add esi, ecx
    mov ax, [esi]
    mov [edi + ecx], ax
    add ecx, 2
    jmp copy_loop

copy_end:
    add dword [dest_ptr], 512
    ret


; load_kernel_high: Use LBA addressing to load kernel
load_kernel_high:
    cmp word [sectors_left], 0
    je kernel_loaded

    ; Update the LBA in disk packet
    mov eax, [current_lba]
    mov [disk_packet + 8], eax

    ; Read sector using Extended Read
    mov ah, 0x42
    mov dl, [BOOT_DRIVE]
    mov si, disk_packet
    int 0x13
    jc disk_error

    ; Copy sector to high memory
    call copy_sector

    ; Update counters
    inc dword [current_lba]
    dec word [sectors_left]
    jmp load_kernel_high

kernel_loaded:
    ret

disk_error:
    ; Simplified error handling
    cli
    hlt
    jmp $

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

    ; Jump to kernels entry point at 1MB.
    jmp setup_paging

setup_paging:
    ; Set up Page Directory
    mov eax, PAGE_TABLE1
    or eax, 0x3  ; Present, RW
    mov [PAGE_DIRECTORY], eax
    mov [PAGE_DIRECTORY + (0xC0000000 >> 22) * 4], eax

    mov eax, PAGE_TABLE2
    or eax, 0x3
    mov [PAGE_DIRECTORY + (0xC0400000 >> 22) * 4], eax

    ; Set up Page Table 1 (Identity map 0-4MB)
    mov ecx, 0
.page_table1_loop:
    mov eax, ecx
    shl eax, 12
    or eax, 0x3  ; Present, RW
    mov [PAGE_TABLE1 + ecx * 4], eax
    add ecx, 1
    cmp ecx, 1024
    jne .page_table1_loop

    ; Set up Page Table 2 (Map 0xC0400000 - 0xC0800000 to 0x00400000)
    mov ecx, 0
.page_table2_loop:
    mov eax, 1024
    add eax, ecx
    shl eax, 12  ; Multiply by 4KB (shift left by 12 bits)
    or eax, 0x3  ; Present, RW
    mov [PAGE_TABLE2 + ecx * 4], eax
    add ecx, 1
    cmp ecx, 1024
    jne .page_table2_loop

    ; Load Page Directory into CR3
    mov eax, PAGE_DIRECTORY
    mov cr3, eax

    ; Enable Paging
    mov eax, cr0
    or eax, 0x80000000
    mov cr0, eax

    jmp 0xC0100000

[bits 16]
start:
    mov [BOOT_DRIVE], dl    ; Store boot drive number

    cli
    cld

    ; Set up temporary stack.
    mov ax, TEMP_STACK_LOCATION
    mov sp, ax

    ; Enable A20
    call enable_a20

    ; Enter unreal mode to load flat segments
    call enter_unreal_mode

    ; Detect available memory
    call detect_memory

    ; Load kernel sectors into high memory
    call load_kernel_high

    ; Switch to protected mode
    call switch_to_pm

    cli
    hlt
    jmp $


times 510-($-$$) db 0
dw 0xAA55
