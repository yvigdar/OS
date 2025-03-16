global permhlt

; Function that will permanently halt the CPU
permhlt:
    cli
    hlt
    jmp $
