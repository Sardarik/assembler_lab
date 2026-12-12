#include "matrix.h"

#include <stdint.h>
#include <stddef.h>
#include <string.h>

#define PROGRESS_STEP 4096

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

MatrixResult matrix_trace_inline(
    const MatrixInput *input,
    ProgressCallback callback,
    void *ctx)
{
    MatrixResult result = {
        .status = LAB_OK,
        .trace_a = 0,
        .trace_ab = 0
    };

    if (input == NULL) {
        result.status = LAB_EBADARG;
        return result;
    }

    size_t n = input->rows;
    size_t ld = input->ld;

    if (input->tag != LAB_TAG ||
        input->rows != input->cols ||
        ld < n ||
        (n != 0 && (input->a == NULL || input->b == NULL))) {
        result.status = LAB_EBADARG;
        return result;
    }

    if (n == 0) {
        report_progress(callback, ctx, 0, 0);
        return result;
    }

    if (n > SIZE_MAX / ld) {
        result.status = LAB_EOVERFLOW;
        return result;
    }

    size_t matrix_elements = n * ld;

    if (matrix_elements > SIZE_MAX / sizeof(int32_t)) {
        result.status = LAB_EOVERFLOW;
        return result;
    }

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

    report_progress(callback, ctx, 0, total);

    /*
     * trace(A) = sum(A[i][i]).
     * Обработка блоками не более PROGRESS_STEP элементов.
     */
    size_t index = 0;

    while (index < n) {
        size_t count = n - index;
        size_t until_report = PROGRESS_STEP - (done - last_reported);

        if (count > until_report) {
            count = until_report;
        }

        for (size_t k = 0; k < count; ++k) {
            size_t i = index + k;
            int32_t value = input->a[i * ld + i];
            int64_t next;

            if (__builtin_add_overflow(
                    result.trace_a,
                    (int64_t)value,
                    &next)) {
                result.status = LAB_EOVERFLOW;
                return result;
            }

            int64_t sum = result.trace_a;

            __asm__ volatile (
                "addq %[value], %[sum]"
                : [sum] "+r" (sum)
                : [value] "r" ((int64_t)value)
                : "cc"
            );

            result.trace_a = sum;
        }

        index += count;
        done += count;

        if (done - last_reported >= PROGRESS_STEP) {
            report_progress(callback, ctx, done, total);
            last_reported = done;
        }
    }

    /*
     * trace(A*B) = sum(A[i][j] * B[j][i]).
     * Матрица A*B явно не создаётся.
     */
    index = 0;

    while (index < square) {
        size_t count = square - index;
        size_t until_report = PROGRESS_STEP - (done - last_reported);

        if (count > until_report) {
            count = until_report;
        }

        for (size_t k = 0; k < count; ++k) {
            size_t current = index + k;
            size_t i = current / n;
            size_t j = current % n;

            int32_t av = input->a[i * ld + j];
            int32_t bv = input->b[j * ld + i];

            __int128 product = (__int128)av * (__int128)bv;
            __int128 next;

            if (__builtin_add_overflow(
                    result.trace_ab,
                    product,
                    &next)) {
                result.status = LAB_EOVERFLOW;
                return result;
            }

            /*
             * Представляем аккумулятор и произведение
             * двумя 64-битными частями.
             */
            unsigned __int128 old_bits;
            memcpy(&old_bits, &result.trace_ab, sizeof(old_bits));

            uint64_t sum_lo = (uint64_t)old_bits;
            uint64_t sum_hi = (uint64_t)(old_bits >> 64);

            uint64_t product_lo = (uint64_t)(unsigned __int128)product;
            uint64_t product_hi = product < 0 ? UINT64_MAX : 0;

            /*
             * Extended inline assembly:
             * складываем 128-битные числа как пару
             * 64-битных частей с переносом.
             *
             * & — earlyclobber: выходные регистры
             * не могут совпадать с входными.
             */
            __asm__ volatile (
                "addq %[product_lo], %[sum_lo]\n\t"
                "adcq %[product_hi], %[sum_hi]"
                : [sum_lo] "+&r" (sum_lo),
                  [sum_hi] "+&r" (sum_hi)
                : [product_lo] "r" (product_lo),
                  [product_hi] "r" (product_hi)
                : "cc"
            );

            unsigned __int128 combined =
                ((unsigned __int128)sum_hi << 64) | sum_lo;

            memcpy(&result.trace_ab, &combined, sizeof(combined));
        }

        index += count;
        done += count;

        if (done - last_reported >= PROGRESS_STEP) {
            report_progress(callback, ctx, done, total);
            last_reported = done;
        }
    }

    if (last_reported != total) {
        report_progress(callback, ctx, total, total);
    }

    return result;
}
