global outb
global inb
global outw
global inw


; outb - send a byte to an I/O port
; stack: [esp + 8] the data byte
;        [esp + 4] the I/O port
;        [esp    ] return address
outb:
    mov al, [esp + 8]   ; data to be sent
    mov dx, [esp + 4]   ; address of the I/O port
    out dx, al          ; send the data
    ret


; inb - gets a byte from an I/O port
; stack: [esp + 4] The address of the I/O port
;        [esp    ] The return address
inb:
    mov dx, [esp + 4]
    in al, dx
    ret


; outw - send a word to an I/O port
; stack: [esp + 8] the data word
;        [esp + 4] the I/O port
;        [esp    ] return address
outw:
    mov ax, [esp + 8]   ; data word to be sent
    mov dx, [esp + 4]   ; address of the I/O port
    out dx, ax          ; send the data word
    ret


; inw - gets a word from an I/O port
; stack: [esp + 4] The address of the I/O port
;        [esp    ] The return address
inw:
    mov dx, [esp + 4]   ; I/O port address
    in ax, dx           ; get the word from the port
    ret
