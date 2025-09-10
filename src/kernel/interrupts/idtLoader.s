global loadIDT

; loadIDT - Loads the IDT
; stack: [esp + 4] the address of the first entry in the IDT
;        [esp    ] the return address
loadIDT:
    mov eax, [esp + 4]  ; load the address of the IDT into register eax
    lidt [eax]          ; load the IDT
    ret
