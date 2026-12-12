#include "matrix.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <limits.h>

#define PROGRESS_STEP 4096

typedef struct {
    size_t previous;
    size_t calls;
    size_t total;
} ProgressState;

static void progress_callback(size_t done, size_t total, void *ctx)
{
    ProgressState *state = ctx;

    assert(done >= state->previous);
    assert(done <= total);

    if (state->calls > 0) {
        assert(done - state->previous <= PROGRESS_STEP);
    }

    state->previous = done;
    state->total = total;
    state->calls++;
}

static void print_i128(__int128 value)
{
    char buffer[64];
    size_t pos = 0;
    int negative = value < 0;

    unsigned __int128 magnitude =
        negative ? (unsigned __int128)(-(value + 1)) + 1
                 : (unsigned __int128)value;

    do {
        buffer[pos++] = '0' + magnitude % 10;
        magnitude /= 10;
    } while (magnitude != 0);

    if (negative) {
        putchar('-');
    }

    while (pos > 0) {
        putchar(buffer[--pos]);
    }
}

int main(void)
{
    /* Тест 1. Матрицы 2x2 с ld=3. */
    int32_t a[] = {
        1, 2, 999,
        3, 4, 999
    };

    int32_t b[] = {
        5, 6, 888,
        7, 8, 888
    };

    MatrixInput input = {
        .a = a,
        .b = b,
        .rows = 2,
        .cols = 2,
        .tag = LAB_TAG,
        .ld = 3
    };

    ProgressState progress = {0};

    MatrixResult result = matrix_trace_ref(
        &input, progress_callback, &progress);

    assert(result.status == LAB_OK);
    assert(result.trace_a == 5);
    assert(result.trace_ab == 69);
    assert(progress.previous == 6);
    assert(progress.total == 6);
    assert(progress.calls >= 2);

    printf("Strided matrix test: OK\n");
    printf("trace(A) = %lld\n", (long long)result.trace_a);
    printf("trace(A*B) = ");
    print_i128(result.trace_ab);
    putchar('\n');

    /* Тест 2. Пустая матрица. */
    MatrixInput empty = {
        .a = NULL,
        .b = NULL,
        .rows = 0,
        .cols = 0,
        .tag = LAB_TAG,
        .ld = 0
    };

    ProgressState empty_progress = {0};

    result = matrix_trace_ref(
        &empty, progress_callback, &empty_progress);

    assert(result.status == LAB_OK);
    assert(result.trace_a == 0);
    assert(result.trace_ab == 0);
    assert(empty_progress.calls == 1);
    assert(empty_progress.previous == 0);
    assert(empty_progress.total == 0);

    printf("Empty matrix test: OK\n");

    /* Тест 3. Матрица 1x1 с отрицательными числами. */
    int32_t a_single[] = {-7};
    int32_t b_single[] = {3};

    MatrixInput single = {
        .a = a_single,
        .b = b_single,
        .rows = 1,
        .cols = 1,
        .tag = LAB_TAG,
        .ld = 1
    };

    result = matrix_trace_ref(&single, NULL, NULL);

    assert(result.status == LAB_OK);
    assert(result.trace_a == -7);
    assert(result.trace_ab == -21);

    printf("Single element negative test: OK\n");

    /* Тест 4. Граничное значение INT32_MIN. */
    int32_t min_value[] = {INT32_MIN};

    single.a = min_value;
    single.b = min_value;

    result = matrix_trace_ref(&single, NULL, NULL);

    assert(result.status == LAB_OK);
    assert(result.trace_a == INT32_MIN);
    assert(result.trace_ab == ((__int128)1 << 62));

    printf("INT32_MIN boundary test: OK\n");

    /* Тест 5. Граничное значение INT32_MAX. */
    int32_t max_value[] = {INT32_MAX};

    single.a = max_value;
    single.b = max_value;

    result = matrix_trace_ref(&single, NULL, NULL);

    assert(result.status == LAB_OK);
    assert(result.trace_a == INT32_MAX);
    assert(result.trace_ab == (__int128)INT32_MAX * INT32_MAX);

    printf("INT32_MAX boundary test: OK\n");

    /* Тест 6. Неверный tag. */
    input.tag = 999;

    result = matrix_trace_ref(&input, NULL, NULL);

    assert(result.status == LAB_EBADARG);

    printf("Invalid tag test: OK\n");

    /* Тест 7. Неквадратная матрица. */
    input.tag = LAB_TAG;
    input.cols = 3;

    result = matrix_trace_ref(&input, NULL, NULL);

    assert(result.status == LAB_EBADARG);

    printf("Non-square matrix test: OK\n");

    /* Тест 8. ld меньше n. */
    input.cols = 2;
    input.ld = 1;

    result = matrix_trace_ref(&input, NULL, NULL);

    assert(result.status == LAB_EBADARG);

    printf("Invalid ld test: OK\n");

    /* Тест 9. NULL вместо структуры. */
    result = matrix_trace_ref(NULL, NULL, NULL);

    assert(result.status == LAB_EBADARG);

    printf("NULL input test: OK\n");

    /* Тест 10. Большая матрица и частые уведомления. */
    const size_t n = 65;
    const size_t count = n * n;

    int32_t *large_a = __builtin_malloc(count * sizeof(int32_t));
    int32_t *large_b = __builtin_malloc(count * sizeof(int32_t));

    assert(large_a != NULL);
    assert(large_b != NULL);

    for (size_t i = 0; i < count; ++i) {
        large_a[i] = 1;
        large_b[i] = 1;
    }

    MatrixInput large = {
        .a = large_a,
        .b = large_b,
        .rows = n,
        .cols = n,
        .tag = LAB_TAG,
        .ld = n
    };

    ProgressState large_progress = {0};

    result = matrix_trace_ref(
        &large, progress_callback, &large_progress);

    assert(result.status == LAB_OK);
    assert(result.trace_a == 65);
    assert(result.trace_ab == 65 * 65);
    assert(large_progress.previous == n + n * n);
    assert(large_progress.total == n + n * n);
    assert(large_progress.calls >= 2);

    __builtin_free(large_a);
    __builtin_free(large_b);

    printf("Large matrix and callback test: OK\n");

    printf("\nAll reference tests passed.\n");

    return 0;
}
