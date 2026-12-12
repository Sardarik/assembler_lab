#define _POSIX_C_SOURCE 200809L

#include "matrix.h"
#include "prng.h"

#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define BENCH_ROUNDS 5
#define WARMUP_CALLS 2

typedef MatrixResult (*MatrixFunction)(
    const MatrixInput *,
    ProgressCallback,
    void *
);

typedef struct {
    const char *name;
    MatrixFunction function;
} Implementation;

static volatile uint64_t benchmark_sink;

static double elapsed_seconds(
    struct timespec start,
    struct timespec end
)
{
    return (double)(end.tv_sec - start.tv_sec) +
           (double)(end.tv_nsec - start.tv_nsec) / 1e9;
}

static int compare_double(const void *left, const void *right)
{
    double a = *(const double *)left;
    double b = *(const double *)right;

    return (a > b) - (a < b);
}

static int same_result(MatrixResult a, MatrixResult b)
{
    return a.status == b.status &&
           a.trace_a == b.trace_a &&
           a.trace_ab == b.trace_ab;
}

static int run_benchmark(size_t n, size_t repetitions)
{
    if (n == 0 || repetitions == 0 || n > SIZE_MAX / n) {
        fprintf(stderr, "Invalid benchmark dimensions.\n");
        return 1;
    }

    size_t count = n * n;

    if (count > SIZE_MAX / sizeof(int32_t)) {
        fprintf(stderr, "Matrix allocation size overflow.\n");
        return 1;
    }

    int32_t *a = malloc(count * sizeof(*a));
    int32_t *b = malloc(count * sizeof(*b));

    if (a == NULL || b == NULL) {
        fprintf(stderr, "Memory allocation failed.\n");
        free(a);
        free(b);
        return 1;
    }

    uint64_t state = UINT64_C(0x17A1D5EED);

    for (size_t i = 0; i < count; ++i) {
        a[i] = splitmix64_i32(&state, -100, 100);
        b[i] = splitmix64_i32(&state, -100, 100);
    }

    MatrixInput input = {
        .a = a,
        .b = b,
        .rows = n,
        .cols = n,
        .tag = LAB_TAG,
        .ld = n
    };

    Implementation implementations[] = {
        {"ref", matrix_trace_ref},
        {"asm", matrix_trace_asm},
        {"inline", matrix_trace_inline}
    };

    const size_t implementation_count =
        sizeof(implementations) / sizeof(implementations[0]);

    double samples[3][BENCH_ROUNDS];

    MatrixResult expected =
        matrix_trace_ref(&input, NULL, NULL);

    if (expected.status != LAB_OK) {
        fprintf(stderr, "Reference implementation failed.\n");
        free(a);
        free(b);
        return 1;
    }

    /* Проверка корректности всех реализаций. */
    for (size_t k = 0; k < implementation_count; ++k) {
        MatrixResult check =
            implementations[k].function(&input, NULL, NULL);

        if (!same_result(check, expected)) {
            fprintf(stderr, "Result mismatch: %s\n",
                    implementations[k].name);
            free(a);
            free(b);
            return 1;
        }
    }

    /* Прогрев каждой реализации перед измерениями. */
    for (size_t k = 0; k < implementation_count; ++k) {
        for (size_t w = 0; w < WARMUP_CALLS; ++w) {
            MatrixResult result =
                implementations[k].function(&input, NULL, NULL);

            if (!same_result(result, expected)) {
                fprintf(stderr, "Warmup failed: %s\n",
                        implementations[k].name);
                free(a);
                free(b);
                return 1;
            }
        }
    }

    printf("\nn = %zu, repetitions = %zu, rounds = %d\n",
           n, repetitions, BENCH_ROUNDS);
    printf("%-12s %16s\n", "Implementation", "median ns/call");

    /*
     * В каждом раунде меняем начальную реализацию.
     * Это уменьшает влияние постоянного порядка измерений.
     */
    for (size_t round = 0; round < BENCH_ROUNDS; ++round) {
        for (size_t offset = 0;
             offset < implementation_count;
             ++offset) {

            size_t k = (round + offset) % implementation_count;

            struct timespec start;
            struct timespec end;

            if (clock_gettime(CLOCK_MONOTONIC, &start) != 0) {
                perror("clock_gettime");
                free(a);
                free(b);
                return 1;
            }

            uint64_t checksum = 0;

            for (size_t r = 0; r < repetitions; ++r) {
                MatrixResult result =
                    implementations[k].function(&input, NULL, NULL);

                if (!same_result(result, expected)) {
                    fprintf(stderr, "Benchmark result mismatch: %s\n",
                            implementations[k].name);
                    free(a);
                    free(b);
                    return 1;
                }

                checksum += (uint64_t)result.trace_a;
                checksum ^= (uint64_t)result.trace_ab;
                checksum += (uint64_t)(
                    (__uint128_t)result.trace_ab >> 64
                );
            }

            if (clock_gettime(CLOCK_MONOTONIC, &end) != 0) {
                perror("clock_gettime");
                free(a);
                free(b);
                return 1;
            }

            /* Используем результаты вне измеряемого участка. */
            benchmark_sink ^= checksum;

            double seconds = elapsed_seconds(start, end);

            samples[k][round] =
                seconds * 1e9 / (double)repetitions;
        }
    }

    /* Вычисляем медиану отдельно для каждой реализации. */
    for (size_t k = 0; k < implementation_count; ++k) {
        qsort(
            samples[k],
            BENCH_ROUNDS,
            sizeof(samples[k][0]),
            compare_double
        );

        printf("%-12s %16.2f\n",
               implementations[k].name,
               samples[k][BENCH_ROUNDS / 2]);
    }

    printf("Results: identical\n");

    free(a);
    free(b);
    return 0;
}

int main(int argc, char **argv)
{
    if (argc != 3) {
        fprintf(stderr, "Usage: %s N REPETITIONS\n", argv[0]);
        return 2;
    }

    char *end_n;
    char *end_repetitions;

    uintmax_t n = strtoumax(argv[1], &end_n, 10);
    uintmax_t repetitions =
        strtoumax(argv[2], &end_repetitions, 10);

    if (*argv[1] == '\0' || *end_n != '\0' ||
        *argv[2] == '\0' || *end_repetitions != '\0' ||
        n == 0 || repetitions == 0 ||
        n > SIZE_MAX || repetitions > SIZE_MAX) {
        fprintf(stderr, "Invalid arguments.\n");
        return 2;
    }

    return run_benchmark((size_t)n, (size_t)repetitions);
}
