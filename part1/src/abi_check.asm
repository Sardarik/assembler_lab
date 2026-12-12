global abi_check
extern solve_mod

section .text

; int abi_check(uint32_t x)
; Проверяет сохранность callee-saved регистров.

abi_check:
    push rbp
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 8

    ; Устанавливаем контрольные значения
    mov rbp, 0x1111111122222222
    mov rbx, 0x3333333344444444
    mov r12, 0x5555555566666666
    mov r13, 0x7777777788888888
    mov r14, 0x99999999AAAAAAAA
    mov r15, 0xBBBBBBBBCCCCCCCC

    ; Вызываем итоговую рекурсивную функцию
    call solve_mod

    ; Проверяем сохранность регистров
    mov eax, 1

    mov r10, 0x1111111122222222
    cmp rbp, r10
    jne .failed

    mov r10, 0x3333333344444444
    cmp rbx, r10
    jne .failed

    mov r10, 0x5555555566666666
    cmp r12, r10
    jne .failed

    mov r10, 0x7777777788888888
    cmp r13, r10
    jne .failed

    mov r10, 0x99999999AAAAAAAA
    cmp r14, r10
    jne .failed

    mov r10, 0xBBBBBBBBCCCCCCCC
    cmp r15, r10
    jne .failed

    jmp .restore

.failed:
    xor eax, eax

.restore:
    add rsp, 8
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pop rbp
    ret

section .note.GNU-stack noalloc noexec nowrite progbits
