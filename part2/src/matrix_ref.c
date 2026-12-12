#include "matrix.h"

#include <stdint.h>
#include <stddef.h>

#define PROGRESS_STEP 4096

static int add_overflow_i64(int64_t a, int64_t b, int64_t *result)
{
    return __builtin_add_overflow(a, b, result);
}

static void report_progress(
    ProgressCallback callback,
    void *ctx,
    size_t done,
    size_t total)
{
    if (callback != NULL) {
        callback(done, total, ctx);
    }
}

MatrixResult matrix_trace_ref(
    const MatrixInput *input,
    ProgressCallback callback,
    void *ctx)
{
    MatrixResult result = {
        .status = LAB_OK,
        .trace_a = 0,
        .trace_ab = 0
    };

    /* Проверяем указатель на структуру. */
    if (input == NULL) {
        result.status = LAB_EBADARG;
        return result;
    }

    size_t n = input->rows;
    size_t ld = input->ld;

    /* Проверяем параметры. */
    if (input->tag != LAB_TAG ||
        input->rows != input->cols ||
        ld < n ||
        (n != 0 && (input->a == NULL || input->b == NULL))) {
        result.status = LAB_EBADARG;
        return result;
    }

    /* Пустая матрица: оба следа равны нулю. */
    if (n == 0) {
        report_progress(callback, ctx, 0, 0);
        return result;
    }

    /*
     * Проверяем переполнение при вычислении размера
     * матрицы: n * ld * sizeof(int32_t).
     */
    if (n > SIZE_MAX / ld) {
        result.status = LAB_EOVERFLOW;
        return result;
    }

    size_t matrix_elements = n * ld;

    if (matrix_elements > SIZE_MAX / sizeof(int32_t)) {
        result.status = LAB_EOVERFLOW;
        return result;
    }

    /*
     * Общее количество операций:
     * n операций для trace(A)
     * n*n операций для trace(A*B).
     */
    if (n > SIZE_MAX / n) {
        result.status = LAB_EOVERFLOW;
        return result;
    }

    size_t square = n * n;

    if (square > SIZE_MAX - n) {
        result.status = LAB_EOVERFLOW;
        return result;
    }

    size_t total = n + square;
    size_t done = 0;
    size_t last_reported = 0;

    /* Начальное уведомление: до обработки элементов. */
    report_progress(callback, ctx, 0, total);

    /* Вычисляем trace(A). */
    for (size_t i = 0; i < n; ++i) {
        int64_t next;

        int32_t value = input->a[i * ld + i];

        if (add_overflow_i64(result.trace_a, value, &next)) {
            result.status = LAB_EOVERFLOW;
            return result;
        }

        result.trace_a = next;
        ++done;

        if (done - last_reported >= PROGRESS_STEP) {
            report_progress(callback, ctx, done, total);
            last_reported = done;
        }
    }

    /* Вычисляем trace(A*B), не создавая матрицу A*B. */
    for (size_t i = 0; i < n; ++i) {
        for (size_t j = 0; j < n; ++j) {
            int32_t a_value = input->a[i * ld + j];
            int32_t b_value = input->b[j * ld + i];

            __int128 product =
                (__int128)a_value * (__int128)b_value;

            __int128 next;

            if (__builtin_add_overflow(
                    result.trace_ab,
                    product,
                    &next)) {
                result.status = LAB_EOVERFLOW;
                return result;
            }

            result.trace_ab = next;
            ++done;

            if (done - last_reported >= PROGRESS_STEP) {
                report_progress(callback, ctx, done, total);
                last_reported = done;
            }
        }
    }

    /* Последнее уведомление обязательно сообщает о завершении. */
    if (last_reported != total) {
        report_progress(callback, ctx, total, total);
    }

    return result;
}
