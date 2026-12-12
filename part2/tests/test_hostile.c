#include "matrix.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct {
    size_t calls;
    size_t last_done;
    size_t last_total;
    size_t bad_argument;
} HostileState;

void hostile_progress_callback(size_t done, size_t total, void *ctx);

static void run_test(
    const MatrixInput *input,
    const char *name)
{
    HostileState ref_state = {0};
    HostileState asm_state = {0};

    MatrixResult ref = matrix_trace_ref(
        input, hostile_progress_callback, &ref_state);

    MatrixResult actual = matrix_trace_asm(
        input, hostile_progress_callback, &asm_state);

    assert(actual.status == ref.status);
    assert(actual.trace_a == ref.trace_a);
    assert(actual.trace_ab == ref.trace_ab);

    assert(ref_state.calls == asm_state.calls);
    assert(ref_state.last_done == asm_state.last_done);
    assert(ref_state.last_total == asm_state.last_total);

    assert(ref_state.bad_argument == 0);
    assert(asm_state.bad_argument == 0);

    assert(asm_state.last_done == asm_state.last_total);

    printf("%s: OK, callback calls = %zu\n",
           name, asm_state.calls);
}

int main(void)
{
    const size_t n = 65;
    const size_t count = n * n;

    int32_t *a = malloc(count * sizeof(int32_t));
    int32_t *b = malloc(count * sizeof(int32_t));

    assert(a != NULL);
    assert(b != NULL);

    for (size_t i = 0; i < count; ++i) {
        a[i] = (int32_t)(i % 17) - 8;
        b[i] = (int32_t)(i % 13) - 6;
    }

    MatrixInput input = {
        .a = a,
        .b = b,
        .rows = n,
        .cols = n,
        .tag = LAB_TAG,
        .ld = n
    };

    run_test(&input, "Hostile callback");

    free(a);
    free(b);

    MatrixInput empty = {
        .a = NULL,
        .b = NULL,
        .rows = 0,
        .cols = 0,
        .tag = LAB_TAG,
        .ld = 0
    };

    run_test(&empty, "Hostile callback with empty matrix");

    printf("\nAll hostile callback tests passed.\n");

    return 0;
}
