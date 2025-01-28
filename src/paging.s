[BITS 32]
[GLOBAL enable_paging]
[GLOBAL invalidate_page]

; Function to enable paging
enable_paging:
    push ebp
    mov ebp, esp
    
    ; Load page directory address into CR3
    mov eax, [ebp + 8]
    mov cr3, eax
    
    ; Enable paging bit in CR0
    mov eax, cr0
    or eax, 0x80000000
    mov cr0, eax
    
    mov esp, ebp
    pop ebp
    ret

; Function to invalidate a page in the TLB
invalidate_page:
    push ebp
    mov ebp, esp
    
    ; Invalidate the page
    mov eax, [ebp + 8]
    invlpg [eax]
    
    mov esp, ebp
    pop ebp
    ret