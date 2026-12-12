default rel

global hostile_progress_callback

section .text

; void hostile_progress_callback(size_t done, size_t total, void *ctx)
;
; Контекст:
;   +0  calls
;   +8  last_done
;   +16 last_total
;   +24 bad_argument

hostile_progress_callback:
    ; Сохраняем нужные значения во временных caller-saved регистрах.
    mov r10, rdx
    mov r8, rdi
    mov r9, rsi

    ; Проверяем done <= total.
    cmp r8, r9
    jbe .valid

    mov qword [r10 + 24], 1

.valid:
    ; Сохраняем данные вызова.
    inc qword [r10]
    mov [r10 + 8], r8
    mov [r10 + 16], r9

    ; Намеренно портим все caller-saved GPR.
    xor eax, eax
    xor ecx, ecx
    xor edx, edx
    xor esi, esi
    xor edi, edi
    xor r8d, r8d
    xor r9d, r9d
    xor r10d, r10d
    xor r11d, r11d

    ; Намеренно портим все XMM-регистры.
    pxor xmm0, xmm0
    pxor xmm1, xmm1
    pxor xmm2, xmm2
    pxor xmm3, xmm3
    pxor xmm4, xmm4
    pxor xmm5, xmm5
    pxor xmm6, xmm6
    pxor xmm7, xmm7
    pxor xmm8, xmm8
    pxor xmm9, xmm9
    pxor xmm10, xmm10
    pxor xmm11, xmm11
    pxor xmm12, xmm12
    pxor xmm13, xmm13
    pxor xmm14, xmm14
    pxor xmm15, xmm15

    cld
    ret

section .note.GNU-stack noalloc noexec nowrite progbits
