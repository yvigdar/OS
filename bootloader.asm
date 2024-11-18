[org 0x7c00]    ; Assembler starts at 0x7c00
[bits 16]       ; 16-bit mode - real mode

; Data
jmp start


BOOT_MSG: db 'Bootloader good', 0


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
    ret 2                  ; Only pop 2 bytes (one parameter) instead of 4

start:

mov sp, 0x7c00   ; Set up stack pointer

; Setup segments and stack
cli           ; Disable interrupts while changing stack
xor ax, ax    ; Clear AX (more efficient than mov ax, 0)
mov ds, ax    ; Data segment
mov es, ax    ; Extra segment
mov ss, ax    ; Stack segment
mov fs, ax    ; Additional segment (not used in real mode much)
mov gs, ax    ; Additional segment (not used in real mode much)
xor bx, bx    ; Clear BX
xor cx, cx    ; Clear CX
xor dx, dx    ; Clear DX
xor si, si    ; Clear SI
xor di, di    ; Clear DI
sti           ; Re-enable interrupts
cld           ; Clear direction flag

mov ax, BOOT_MSG
push ax
call print_string
xor ax, ax


cli                ; Disable interrupts before halt
hlt               ; Halt the CPU
jmp $             ; Infinite loop in case of interrupt wake



times 510-($-$$) db 0   ; Padding to 510 bytes
dw 0xAA55               ; Adding last 2 bytes