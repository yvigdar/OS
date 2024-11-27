[org 0x1000]
[bits 32]

; Constants for video memory
VIDEO_MEMORY equ 0xb8000
WHITE_ON_BLACK equ 0x0f
SCREEN_SIZE equ 2000    ; 80x25 characters = 2000 character positions

start:
    ; First clear the screen
    mov edi, VIDEO_MEMORY
    mov ecx, SCREEN_SIZE    ; Number of character positions
    mov ax, 0x0F20         ; 0x20 is space, 0x0F is white on black
    rep stosw              ; Repeat store word operation
    
    ; Reset video memory pointer
    mov edi, VIDEO_MEMORY
    
    ; Print text
    mov esi, message
    call print_string
    
    ; Halt the CPU
    cli                    ; Clear interrupts
    hlt                    ; Halt the CPU
    jmp $                  ; Just in case an NMI occurs

print_string:
    pusha
.loop:
    ; Load character
    lodsb
    test al, al        ; Check for null terminator
    jz .done
    
    ; Write character and attribute
    mov ah, WHITE_ON_BLACK
    mov [edi], ax
    add edi, 2         ; Move to next character position
    
    jmp .loop
    
.done:
    popa
    ret

message db 'Hello from kernel! Now in Protected Mode', 0

times 512-($-$$) db 0  ; Pad first sector to 512 bytes