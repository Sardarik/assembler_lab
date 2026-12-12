global popcount_recursive

section .text

; uint32_t popcount_recursive(uint32_t x)
; Вход: EDI
; Выход: EAX

popcount_recursive:
    push rbp
    mov rbp, rsp
    sub rsp, 16

    ; Базовый случай
    test edi, edi
    jz .base_case

    ; Сохраняем младший бит
    mov eax, edi
    and eax, 1
    mov dword [rbp - 4], eax

    ; Вычисляем x >> 1
    shr edi, 1

    ; Рекурсивный вызов
    call popcount_recursive

    ; Прибавляем сохранённый младший бит
    add eax, dword [rbp - 4]

    leave
    ret

.base_case:
    xor eax, eax
    leave
    ret
section .note.GNU-stack noalloc noexec nowrite progbits
