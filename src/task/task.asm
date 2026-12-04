[BITS 32]
section .asm progbits alloc exec nowrite align=16

global user_registers
global restore_general_purpose_registers
global task_return
global task_idle_wait

user_registers:
    mov ax, 0x23
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    ret

restore_general_purpose_registers:
    push ebp
    mov ebp, esp
    mov ebx, [ebp+8]
    mov edi, [ebx]
    mov esi, [ebx+4]
    mov ebp, [ebx+8]
    mov edx, [ebx+16]
    mov ecx, [ebx+20]
    mov eax, [ebx+24]
    mov ebx, [ebx+12]
    add esp, 4
    ret

; STUDENT CHANGE: modified to restore the saved EFLAGS 
; and push the registers pointer correctly
task_return:
    mov ebp, esp
    mov ebx, [ebp+4]
    push dword [ebx+44]
    push dword [ebx+40]
    mov eax, [ebx+36]
    or eax, 0x200
    push eax
    push dword [ebx+32]
    push dword [ebx+28]
    mov ax, [ebx+44]
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    push dword [ebp+4]
    call restore_general_purpose_registers
    add esp, 4
    iretd

; STUDENT CHANGE: created for waiting
task_idle_wait:
    sti
    hlt
    cli
    ret
