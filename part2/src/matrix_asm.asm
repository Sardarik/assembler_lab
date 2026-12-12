default rel

global matrix_trace_asm

%define LAB_OK          0
%define LAB_EOVERFLOW   2
%define LAB_EBADARG     3

%define INPUT_A         0
%define INPUT_B         8
%define INPUT_ROWS      16
%define INPUT_COLS      24
%define INPUT_TAG       32
%define INPUT_LD        40

%define RESULT_STATUS   0
%define RESULT_TRACE_A  8
%define RESULT_TRACE_AB 16

%define PROGRESS_STEP   4096

section .text

; MatrixResult matrix_trace_asm(
;     const MatrixInput *input,
;     ProgressCallback callback,
;     void *ctx
; );
;
; System V AMD64:
; RDI = скрытый указатель на MatrixResult
; RSI = MatrixInput*
; RDX = callback
; RCX = ctx
;
; RAX = указатель на MatrixResult

matrix_trace_asm:
    push rbp
    mov rbp, rsp

    push rbx
    push r12
    push r13
    push r14
    push r15

    sub rsp, 120

    ; Сохраняем аргументы.
    mov rbx, rdi
    mov r12, rsi
    mov r13, rdx
    mov r14, rcx

    ; Инициализация результата.
    mov dword [rbx + RESULT_STATUS], LAB_OK
    mov qword [rbx + RESULT_TRACE_A], 0
    mov qword [rbx + RESULT_TRACE_AB], 0
    mov qword [rbx + RESULT_TRACE_AB + 8], 0

    ; Проверка входной структуры.
    test r12, r12
    jz .badarg

    ; Проверка LAB_TAG.
    cmp qword [r12 + INPUT_TAG], 17
    jne .badarg

    ; Проверка квадратной матрицы.
    mov r15, [r12 + INPUT_ROWS]
    cmp r15, [r12 + INPUT_COLS]
    jne .badarg

    ; Проверка ld >= n.
    mov rax, [r12 + INPUT_LD]
    cmp rax, r15
    jb .badarg
    mov [rbp - 48], rax

    ; Пустая матрица.
    test r15, r15
    jz .empty

    ; Проверка указателей.
    mov rax, [r12 + INPUT_A]
    test rax, rax
    jz .badarg
    mov [rbp - 56], rax

    mov rax, [r12 + INPUT_B]
    test rax, rax
    jz .badarg
    mov [rbp - 64], rax

    ; Проверяем n * ld.
    mov rax, r15
    mul qword [rbp - 48]
    test rdx, rdx
    jnz .overflow

    ; Проверяем, что n * ld * sizeof(int32_t)
    ; помещается в size_t.
    mov rdx, rax
    shr rdx, 62
    test rdx, rdx
    jnz .overflow

    ; Проверяем n * n.
    mov rax, r15
    mul r15
    test rdx, rdx
    jnz .overflow

    ; Проверяем total = n + n*n.
    add rax, r15
    jc .overflow
    mov [rbp - 72], rax

    ; Инициализация счётчиков.
    mov qword [rbp - 80], 0     ; done
    mov qword [rbp - 88], 0     ; last_reported
    mov qword [rbp - 96], 0     ; i
    mov qword [rbp - 104], 0    ; j

    ; Начальное уведомление callback: (0, total).
    test r13, r13
    jz .trace_a_start

    xor rdi, rdi
    mov rsi, [rbp - 72]
    mov rdx, r14
    call r13
    cld

.trace_a_start:
    ; Вычисляем trace(A) = sum(A[i][i]).
    mov qword [rbp - 96], 0

.trace_a_loop:
    mov rax, [rbp - 96]
    cmp rax, r15
    jae .trace_ab_start

    ; Адрес A[i * ld + i].
    mul qword [rbp - 48]
    add rax, [rbp - 96]
    shl rax, 2
    add rax, [rbp - 56]

    ; Знаковое расширение int32_t до int64_t.
    movsxd rdx, dword [rax]

    ; Добавляем элемент к trace(A).
    add [rbx + RESULT_TRACE_A], rdx

    ; Увеличиваем счётчик обработанных элементов.
    inc qword [rbp - 80]

    ; Проверяем, пора ли вызвать callback.
    mov rax, [rbp - 80]
    sub rax, [rbp - 88]
    cmp rax, PROGRESS_STEP
    jb .trace_a_next

    test r13, r13
    jz .trace_a_update_progress

    mov rdi, [rbp - 80]
    mov rsi, [rbp - 72]
    mov rdx, r14
    call r13
    cld

.trace_a_update_progress:
    mov rax, [rbp - 80]
    mov [rbp - 88], rax

.trace_a_next:
    inc qword [rbp - 96]
    jmp .trace_a_loop

.trace_ab_start:
    ; Вычисляем:
    ; trace(A*B) = sum(A[i][j] * B[j][i]).
    ; Матрицу A*B не создаём.

    mov qword [rbp - 96], 0

.outer_loop:
    mov rax, [rbp - 96]
    cmp rax, r15
    jae .calculation_finished

    mov qword [rbp - 104], 0

.inner_loop:
    mov rax, [rbp - 104]
    cmp rax, r15
    jae .next_row

    ; Загружаем A[i][j].
    mov rax, [rbp - 96]
    mul qword [rbp - 48]
    add rax, [rbp - 104]
    shl rax, 2
    add rax, [rbp - 56]

    movsxd r8, dword [rax]

    ; Загружаем B[j][i].
    mov rax, [rbp - 104]
    mul qword [rbp - 48]
    add rax, [rbp - 96]
    shl rax, 2
    add rax, [rbp - 64]

    movsxd rdx, dword [rax]

    ; Умножаем два знаковых int32_t.
    ; Результат помещается в int64_t.
    imul r8, rdx

    ; Знаковое расширение результата до 128 бит.
    mov rdx, r8
    sar rdx, 63

    ; Добавление 128-битного числа:
    ; младшая часть -> [rbx + 16]
    ; старшая часть -> [rbx + 24]
    add [rbx + RESULT_TRACE_AB], r8
    adc [rbx + RESULT_TRACE_AB + 8], rdx

    ; Увеличиваем счётчик.
    inc qword [rbp - 80]

    ; Проверяем интервал callback.
    mov rax, [rbp - 80]
    sub rax, [rbp - 88]
    cmp rax, PROGRESS_STEP
    jb .inner_next

    test r13, r13
    jz .inner_update_progress

    mov rdi, [rbp - 80]
    mov rsi, [rbp - 72]
    mov rdx, r14
    call r13
    cld

.inner_update_progress:
    mov rax, [rbp - 80]
    mov [rbp - 88], rax

.inner_next:
    inc qword [rbp - 104]
    jmp .inner_loop

.next_row:
    inc qword [rbp - 96]
    jmp .outer_loop

.calculation_finished:
    ; Обязательное финальное уведомление.
    mov rax, [rbp - 88]
    cmp rax, [rbp - 72]
    je .return

    test r13, r13
    jz .return

    mov rdi, [rbp - 72]
    mov rsi, [rbp - 72]
    mov rdx, r14
    call r13
    cld

    jmp .return

.empty:
    ; Для пустой матрицы trace(A) = trace(A*B) = 0.
    ; Отправляем единственное уведомление (0, 0).
    test r13, r13
    jz .return

    xor rdi, rdi
    xor rsi, rsi
    mov rdx, r14
    call r13
    cld

    jmp .return

.badarg:
    mov dword [rbx + RESULT_STATUS], LAB_EBADARG
    jmp .return

.overflow:
    mov dword [rbx + RESULT_STATUS], LAB_EOVERFLOW

.return:
    mov rax, rbx

    add rsp, 120

    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx

    pop rbp
    ret

section .note.GNU-stack noalloc noexec nowrite progbits
