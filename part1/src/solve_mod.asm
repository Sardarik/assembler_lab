global solve_mod:function (solve_mod_end - solve_mod)

section .text

; uint32_t solve_mod(uint32_t x)
; Вход: EDI
; Выход: EAX
; Рекурсивная реализация popcount.

solve_mod:
    push rbp
    mov rbp, rsp
    sub rsp, 16

    test edi, edi
    jz .base_case

    mov eax, edi
    and eax, 1
    mov dword [rbp - 4], eax

    shr edi, 1
    call solve_mod

    add eax, dword [rbp - 4]

    leave
    ret

.base_case:
    xor eax, eax
    leave
    ret

solve_mod_end:

section .note.GNU-stack noalloc noexec nowrite progbits
