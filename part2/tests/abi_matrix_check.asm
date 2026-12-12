default rel

global abi_matrix_check
extern matrix_trace_asm

section .text

; int abi_matrix_check(const MatrixInput *input)
;
; Проверяет:
; - RBX, RBP, R12-R15;
; - RSP;
; - Direction Flag;
; - MXCSR control bits;
; - x87 Control Word.

abi_matrix_check:
    push rbp
    push rbx
    push r12
    push r13
    push r14
    push r15

    ; 32 байта результата и локальные данные.
    ; RSP выровнен на 16 байт перед CALL.
    sub rsp, 72

    mov [rsp + 40], rdi
    mov [rsp + 32], rsp

    ; Сохраняем исходные управляющие регистры.
    stmxcsr [rsp + 48]
    fnstcw [rsp + 56]

    ; Устанавливаем отличающиеся допустимые значения.
    mov eax, [rsp + 48]
    xor eax, 0x2000
    mov [rsp + 52], eax
    ldmxcsr [rsp + 52]

    movzx eax, word [rsp + 56]
    xor eax, 0x0100
    mov [rsp + 58], ax
    fldcw [rsp + 58]

    ; Контрольные значения callee-saved регистров.
    mov rbp, 0x1111111122222222
    mov rbx, 0x3333333344444444
    mov r12, 0x5555555566666666
    mov r13, 0x7777777788888888
    mov r14, 0x99999999AAAAAAAA
    mov r15, 0xBBBBBBBBCCCCCCCC

    ; Вызов matrix_trace_asm.
    ; RDI = скрытый указатель на результат.
    ; RSI = MatrixInput*.
    ; RDX = callback.
    ; RCX = ctx.
    mov rdi, rsp
    mov rsi, [rsp + 40]
    xor edx, edx
    xor ecx, ecx
    call matrix_trace_asm

    mov eax, 1

    ; Проверка callee-saved регистров.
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

    ; Проверка RSP.
    cmp rsp, [rsp + 32]
    jne .failed

    ; Проверка Direction Flag.
    pushfq
    pop r10
    test r10, 0x400
    jnz .failed

    ; Проверка управляющих битов MXCSR.
    stmxcsr [rsp + 60]
    mov r10d, [rsp + 60]
    xor r10d, [rsp + 52]
    test r10d, 0xFFC0
    jnz .failed

    ; Проверка x87 Control Word.
    fnstcw [rsp + 64]
    movzx r10d, word [rsp + 64]
    movzx r11d, word [rsp + 58]
    cmp r10d, r11d
    jne .failed

    jmp .restore

.failed:
    xor eax, eax

.restore:
    ; Восстанавливаем исходное состояние FPU/SSE.
    ldmxcsr [rsp + 48]
    fldcw [rsp + 56]

    add rsp, 72

    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pop rbp
    ret

section .note.GNU-stack noalloc noexec nowrite progbits
