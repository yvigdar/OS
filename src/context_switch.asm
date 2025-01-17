[BITS 32]
[GLOBAL context_switch]

; void context_switch(process_context_t* old_context, process_context_t* new_context)
context_switch:
    ; Get function parameters
    mov eax, [esp + 4]   ; old_context
    mov edx, [esp + 8]   ; new_context

    ; Check if we have an old context to save
    test eax, eax
    jz .load_new_context

    ; Save current context
    mov [eax + 0],  ebx    ; Save general purpose registers
    mov [eax + 4],  ecx
    mov [eax + 8],  edx
    mov [eax + 12], esi
    mov [eax + 16], edi
    mov [eax + 20], ebp

    ; Save stack pointer (adjusted for return address)
    lea ecx, [esp + 4]
    mov [eax + 24], ecx

    ; Save instruction pointer (return address)
    mov ecx, [esp]
    mov [eax + 28], ecx

    ; Save EFLAGS
    pushfd
    pop ecx
    mov [eax + 32], ecx

.load_new_context:
    ; Load new context
    mov ebx, [edx + 0]     ; Restore general purpose registers
    mov ecx, [edx + 4]
    mov esi, [edx + 12]
    mov edi, [edx + 16]
    mov ebp, [edx + 20]

    ; Restore stack pointer
    mov esp, [edx + 24]

    ; Push EFLAGS and restore
    push dword [edx + 32]  ; EFLAGS
    popfd

    ; Push return address (EIP)
    push dword [edx + 28]

    ; Return to new context
    ret