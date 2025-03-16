global outb
global inb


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

