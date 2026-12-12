#include "matrix.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <limits.h>

#define PROGRESS_STEP 4096

typedef struct {
    size_t previous;
    size_t total;
    size_t calls;
} ProgressState;

static void progress_callback(size_t done, size_t total, void *ctx)
{
    ProgressState *state = ctx;

    assert(done >= state->previous);
    assert(done <= total);

    if (state->calls > 0) {
        assert(done - state->previous <= PROGRESS_STEP);
        assert(total == state->total);
    }

    state->previous = done;
    state->total = total;
    state->calls++;
}

static void compare_results(
    const MatrixInput *input,
    const char *test_name)
{
    ProgressState ref_progress = {0};
    ProgressState asm_progress = {0};
    ProgressState inline_progress = {0};

    MatrixResult ref = matrix_trace_ref(
        input, progress_callback, &ref_progress);

    MatrixResult actual = matrix_trace_asm(
        input, progress_callback, &asm_progress);

    MatrixResult inline_result = matrix_trace_inline(
        input, progress_callback, &inline_progress);

    assert(actual.status == ref.status);
    assert(actual.trace_a == ref.trace_a);
    assert(actual.trace_ab == ref.trace_ab);

    assert(inline_result.status == ref.status);
    assert(inline_result.trace_a == ref.trace_a);
    assert(inline_result.trace_ab == ref.trace_ab);

    assert(asm_progress.calls == ref_progress.calls);
    assert(asm_progress.previous == ref_progress.previous);
    assert(asm_progress.total == ref_progress.total);

    assert(inline_progress.calls == ref_progress.calls);
    assert(inline_progress.previous == ref_progress.previous);
    assert(inline_progress.total == ref_progress.total);

    printf("%s: OK\n", test_name);
}

int main(void)
{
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

    compare_results(&input, "Strided matrix");

    MatrixInput empty = {
        .a = NULL,
        .b = NULL,
        .rows = 0,
        .cols = 0,
        .tag = LAB_TAG,
        .ld = 0
    };

    compare_results(&empty, "Empty matrix");

    int32_t min_value[] = {INT32_MIN};

    MatrixInput single = {
        .a = min_value,
        .b = min_value,
        .rows = 1,
        .cols = 1,
        .tag = LAB_TAG,
        .ld = 1
    };

    compare_results(&single, "INT32_MIN");

    int32_t max_value[] = {INT32_MAX};

    single.a = max_value;
    single.b = max_value;

    compare_results(&single, "INT32_MAX");

    input.tag = 999;
    compare_results(&input, "Invalid tag");

    input.tag = LAB_TAG;
    input.cols = 3;
    compare_results(&input, "Non-square matrix");

    input.cols = 2;
    input.ld = 1;
    compare_results(&input, "Invalid ld");

    compare_results(NULL, "NULL input");

    const size_t n = 65;
    const size_t count = n * n;

    int32_t *large_a = malloc(count * sizeof(int32_t));
    int32_t *large_b = malloc(count * sizeof(int32_t));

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

    compare_results(&large, "Large matrix and callback");

    free(large_a);
    free(large_b);

    printf("\nAll ASM comparison tests passed.\n");

    return 0;
}
