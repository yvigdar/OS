global enable_paging
global load_page_directory
global invalidate_tlb

; enable_paging - enables paging
; stack: [esp    ] return address
enable_paging:
    push ebx
    
    ; enable paging bit
    mov ebx, cr0
    or ebx, 0x80000000
    mov cr0, ebx

    pop ebx ; load the saved value into ebx

    ret
    

; load_page_directory - loads the wanted page directory into cr3
; stack: [esp + 4] the address of the page directory
;        [esp    ] return address
load_page_directory:
    mov eax, [esp + 4]
    mov cr3, eax
    ret

; invalidate_tlb - invalidates the current tlb data
invalidate_tlb:
    ; invalidate any TLB references to virtual address 0
    invlpg [0]
    ret
