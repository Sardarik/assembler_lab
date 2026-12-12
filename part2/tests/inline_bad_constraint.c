#include <stdio.h>

__attribute__((noinline))
static int bad_constraint(void)
{
    int value = 42;

    /*
     * ОШИБКА: используется только входной constraint "m".
     * Компилятор не знает, что asm изменяет value.
     */
    __asm__ volatile (
        "movl $7, %0"
        :
        : "m" (value)
    );

    return value;
}

__attribute__((noinline))
static int good_constraint(void)
{
    int value = 42;

    /*
     * ПРАВИЛЬНО: "+m" означает чтение и запись.
     */
    __asm__ volatile (
        "movl $7, %0"
        : "+m" (value)
    );

    return value;
}

int main(void)
{
    printf("Incorrect constraint: %d\n", bad_constraint());
    printf("Correct constraint:   %d\n", good_constraint());

    return 0;
}
