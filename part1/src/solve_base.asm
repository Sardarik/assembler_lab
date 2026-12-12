global solve_base:function (solve_base_end - solve_base)

section .text

solve_base:
    xor eax, eax
    mov ecx, 32

.base_loop:
    shr edi, 1
    adc eax, 0
    dec ecx
    jnz .base_loop
    ret

solve_base_end:

section .note.GNU-stack noalloc noexec nowrite progbits
