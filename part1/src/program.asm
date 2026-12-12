global _start:function (_start_end - _start)
global input:data (4)
global res_base:data (4)
global res_mod:data (4)
global ok:data (1)
global mismatches:data (8)
global seed:data (4)
global done
global solve_base:function (solve_base_end - solve_base)
extern solve_mod

section .data
input:       dd 0xAAAAAAAA
res_base:    dd 0
res_mod:     dd 0
ok:          db 0
mismatches:  dq 0
seed:        dd 0x12345678

%ifdef SELFTEST
test_remaining: dd 0

test_values:
    dd 0
    dd 1
    dd 2
    dd 4
    dd 8
    dd 16
    dd 32
    dd 64
    dd 128
    dd 256
    dd 512
    dd 1024
    dd 2048
    dd 4096
    dd 8192
    dd 16384
    dd 32768
    dd 65536
    dd 131072
    dd 262144
    dd 524288
    dd 1048576
    dd 2097152
    dd 4194304
    dd 8388608
    dd 16777216
    dd 33554432
    dd 67108864
    dd 134217728
    dd 268435456
    dd 536870912
    dd 1073741824
    dd 0x80000000
    dd 0xFFFFFFFF
    dd 0xAAAAAAAA
    dd 0x55555555
    dd 0xFFFFFFFE
    dd 0x7FFFFFFF

test_values_count equ ($ - test_values) / 4
%endif

section .text

_start:

%ifdef SELFTEST

    ; Сбрасываем число несовпадений
    mov qword [rel mismatches], 0

    ; Проверяем граничные значения
    lea rsi, [rel test_values]
    mov dword [rel test_remaining], test_values_count

.boundary_loop:
    mov eax, [rsi]
    mov [rel input], eax

    call check_one

    add rsi, 4
    dec dword [rel test_remaining]
    jnz .boundary_loop

    ; Проверяем 1 000 000 псевдослучайных чисел
    mov dword [rel test_remaining], 1000000

.random_loop:
    ; Генератор xorshift32
    mov eax, [rel seed]

    mov edx, eax
    shl edx, 13
    xor eax, edx

    mov edx, eax
    shr edx, 17
    xor eax, edx

    mov edx, eax
    shl edx, 5
    xor eax, edx

    mov [rel seed], eax
    mov [rel input], eax

    call check_one

    dec dword [rel test_remaining]
    jnz .random_loop

%else

    ; Обычный режим: проверяем одно входное значение
    mov qword [rel mismatches], 0
    call check_one

%endif

    ; ok = 1, если несовпадений нет
    cmp qword [rel mismatches], 0
    sete byte [rel ok]

    ; Код завершения: 0 при успехе, 1 при ошибке
    movzx edi, byte [rel ok]
    xor edi, 1
    mov eax, 60

done:
    syscall

_start_end:

; --------------------------------------------------
; check_one: запускает обе реализации и сравнивает
; результаты для значения input.
; --------------------------------------------------
check_one:
    ; Сохраняем RSI: вызывающий код использует его как указатель
    ; на массив тестовых значений. Push также выравнивает стек.
    push rsi

    mov edi, [rel input]
    call solve_base
    mov [rel res_base], eax

    mov edi, [rel input]
    call solve_mod
    mov [rel res_mod], eax

    mov eax, [rel res_base]
    cmp eax, [rel res_mod]
    je .check_done

    inc qword [rel mismatches]

.check_done:
    pop rsi
    ret

; --------------------------------------------------
; solve_base: итеративный подсчёт единичных битов
; Вход: EDI
; Выход: EAX
; --------------------------------------------------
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

; --------------------------------------------------
; solve_mod: рекурсивный подсчёт единичных битов
; Вход: EDI
; Выход: EAX
; --------------------------------------------------

section .note.GNU-stack noalloc noexec nowrite progbits
