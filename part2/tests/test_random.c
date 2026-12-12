#include "matrix.h"
#include "prng.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#define TEST_CASES 100000

static uint64_t rng_state = UINT64_C(0x17A1D5EED);

static void compare_one(size_t test_number)
{
    size_t n = splitmix64_next(&rng_state) % 10;
    size_t ld = n + splitmix64_next(&rng_state) % 5;

    size_t count = n * ld;

    int32_t *a = NULL;
    int32_t *b = NULL;

    if (count != 0) {
        a = malloc(count * sizeof(int32_t));
        b = malloc(count * sizeof(int32_t));

        assert(a != NULL);
        assert(b != NULL);

        for (size_t i = 0; i < count; ++i) {
            a[i] = (int32_t)(uint32_t)splitmix64_next(&rng_state);
            b[i] = (int32_t)(uint32_t)splitmix64_next(&rng_state);
        }
    }

    MatrixInput input = {
        .a = a,
        .b = b,
        .rows = n,
        .cols = n,
        .tag = LAB_TAG,
        .ld = ld
    };

    MatrixResult ref = matrix_trace_ref(&input, NULL, NULL);
    MatrixResult actual = matrix_trace_asm(&input, NULL, NULL);
    MatrixResult inline_result = matrix_trace_inline(&input, NULL, NULL);

    if (actual.status != ref.status ||
        actual.trace_a != ref.trace_a ||
        actual.trace_ab != ref.trace_ab ||
        inline_result.status != ref.status ||
        inline_result.trace_a != ref.trace_a ||
        inline_result.trace_ab != ref.trace_ab) {
        fprintf(stderr, "Mismatch in test %zu\n", test_number);
        fprintf(stderr, "n=%zu, ld=%zu\n", n, ld);
        fprintf(stderr, "Reference: status=%d, trace_a=%lld\n",
                ref.status, (long long)ref.trace_a);
        fprintf(stderr, "ASM: status=%d, trace_a=%lld\n",
                actual.status, (long long)actual.trace_a);
        fprintf(stderr, "Inline: status=%d, trace_a=%lld\n",
                inline_result.status, (long long)inline_result.trace_a);
        abort();
    }

    free(a);
    free(b);
}

int main(void)
{
    printf("SplitMix64 seed: 0x%016llX\n",
           (unsigned long long)rng_state);

    for (size_t i = 0; i < TEST_CASES; ++i) {
        compare_one(i);
    }

    printf("%d random tests passed.\n", TEST_CASES);

    return 0;
}
