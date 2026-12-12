#include "matrix.h"
#include "prng.h"

#include <errno.h>
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef MatrixResult (*MatrixFunction)(
    const MatrixInput *, ProgressCallback, void *);

static void usage(const char *program)
{
    printf(
        "Usage: %s [options]\n"
        "  --n N             Matrix dimension (default: 4)\n"
        "  --ld N            Row stride (default: n)\n"
        "  --min X           Minimum int32 value (default: -10)\n"
        "  --max X           Maximum int32 value (default: 10)\n"
        "  --seed N          SplitMix64 seed (decimal or 0x-prefixed)\n"
        "  --impl NAME       ref, asm, or inline (default: asm)\n"
        "  --quiet           Do not print matrix contents\n"
        "  --help            Show this help\n",
        program);
}

static int parse_unsigned(const char *s, uintmax_t *value)
{
    char *end;
    if (s[0] == '-')
        return 0;

    errno = 0;
    uintmax_t x = strtoumax(s, &end, 0);
    if (errno == ERANGE || end == s || *end != '\0')
        return 0;

    *value = x;
    return 1;
}

static int parse_i32(const char *s, int32_t *value)
{
    char *end;
    errno = 0;
    intmax_t x = strtoimax(s, &end, 0);

    if (errno == ERANGE || end == s || *end != '\0' ||
        x < INT32_MIN || x > INT32_MAX)
        return 0;

    *value = (int32_t)x;
    return 1;
}

static void print_int128(__int128 value)
{
    char digits[40];
    size_t length = 0;
    unsigned __int128 magnitude;

    if (value < 0)
        magnitude = (unsigned __int128)(-(value + 1)) + 1;
    else
        magnitude = (unsigned __int128)value;

    do {
        digits[length++] = (char)('0' + magnitude % 10);
        magnitude /= 10;
    } while (magnitude != 0);

    if (value < 0)
        putchar('-');

    while (length != 0)
        putchar(digits[--length]);
}

static void print_matrix(const char *name, const int32_t *matrix,
                         size_t n, size_t ld)
{
    printf("%s:\n", name);

    for (size_t i = 0; i < n; ++i) {
        for (size_t j = 0; j < n; ++j)
            printf("%11" PRId32, matrix[i * ld + j]);
        putchar('\n');
    }
}

static const char *status_name(LabStatus status)
{
    switch (status) {
    case LAB_OK:       return "LAB_OK";
    case LAB_EEMPTY:   return "LAB_EEMPTY";
    case LAB_EOVERFLOW:return "LAB_EOVERFLOW";
    case LAB_EBADARG:  return "LAB_EBADARG";
    default:           return "UNKNOWN_STATUS";
    }
}

int main(int argc, char **argv)
{
    size_t n = 4;
    size_t ld = 0;
    int ld_was_set = 0;

    int32_t min_value = -10;
    int32_t max_value = 10;

    uint64_t seed = 0;
    int seed_was_set = 0;
    int quiet = 0;

    const char *impl = "asm";
    MatrixFunction compute = matrix_trace_asm;

    for (int i = 1; i < argc; ++i) {
        const char *option = argv[i];

        if (strcmp(option, "--help") == 0) {
            usage(argv[0]);
            return 0;
        }

        if (strcmp(option, "--quiet") == 0) {
            quiet = 1;
            continue;
        }

        if (i + 1 >= argc) {
            fprintf(stderr, "Missing value for option: %s\n", option);
            return 2;
        }

        const char *arg = argv[++i];
        uintmax_t number;

        if (strcmp(option, "--n") == 0) {
            if (!parse_unsigned(arg, &number) || number > SIZE_MAX) {
                fprintf(stderr, "Invalid matrix dimension: %s\n", arg);
                return 2;
            }
            n = (size_t)number;
        } else if (strcmp(option, "--ld") == 0) {
            if (!parse_unsigned(arg, &number) || number > SIZE_MAX) {
                fprintf(stderr, "Invalid leading dimension: %s\n", arg);
                return 2;
            }
            ld = (size_t)number;
            ld_was_set = 1;
        } else if (strcmp(option, "--min") == 0) {
            if (!parse_i32(arg, &min_value)) {
                fprintf(stderr, "Invalid minimum value: %s\n", arg);
                return 2;
            }
        } else if (strcmp(option, "--max") == 0) {
            if (!parse_i32(arg, &max_value)) {
                fprintf(stderr, "Invalid maximum value: %s\n", arg);
                return 2;
            }
        } else if (strcmp(option, "--seed") == 0) {
            if (!parse_unsigned(arg, &number) || number > UINT64_MAX) {
                fprintf(stderr, "Invalid seed: %s\n", arg);
                return 2;
            }
            seed = (uint64_t)number;
            seed_was_set = 1;
        } else if (strcmp(option, "--impl") == 0) {
            impl = arg;
        } else {
            fprintf(stderr, "Unknown option: %s\n", option);
            return 2;
        }
    }

    if (!ld_was_set)
        ld = n;

    if (ld < n) {
        fprintf(stderr, "Invalid dimensions: ld must be >= n.\n");
        return 2;
    }

    if (min_value > max_value) {
        fprintf(stderr, "Invalid range: --min must be <= --max.\n");
        return 2;
    }

    if (strcmp(impl, "ref") == 0)
        compute = matrix_trace_ref;
    else if (strcmp(impl, "asm") == 0)
        compute = matrix_trace_asm;
    else if (strcmp(impl, "inline") == 0)
        compute = matrix_trace_inline;
    else {
        fprintf(stderr, "Unknown implementation: %s\n", impl);
        return 2;
    }

    if (!seed_was_set) {
        time_t now = time(NULL);
        if (now == (time_t)-1) {
            fprintf(stderr, "Could not obtain current time.\n");
            return 1;
        }
        seed = (uint64_t)now;
    }

    if (n != 0 && ld > SIZE_MAX / n) {
        fprintf(stderr, "Matrix size overflows size_t.\n");
        return 2;
    }

    size_t count = n * ld;

    if (count > SIZE_MAX / sizeof(int32_t)) {
        fprintf(stderr, "Matrix allocation size overflows size_t.\n");
        return 2;
    }

    int32_t *a = NULL;
    int32_t *b = NULL;

    if (count != 0) {
        a = malloc(count * sizeof(*a));
        b = malloc(count * sizeof(*b));

        if (a == NULL || b == NULL) {
            fprintf(stderr, "Memory allocation failed.\n");
            free(a);
            free(b);
            return 1;
        }
    }

    uint64_t rng_state = seed;

    for (size_t i = 0; i < count; ++i) {
        a[i] = splitmix64_i32(&rng_state, min_value, max_value);
        b[i] = splitmix64_i32(&rng_state, min_value, max_value);
    }

    MatrixInput input = {
        .a = a,
        .b = b,
        .rows = n,
        .cols = n,
        .tag = LAB_TAG,
        .ld = ld
    };

    printf("Seed: 0x%016" PRIx64 "\n", seed);
    printf("Implementation: %s\n", impl);
    printf("Matrix: %zu x %zu, ld=%zu, values in [%" PRId32
           ", %" PRId32 "]\n", n, n, ld, min_value, max_value);

    if (!quiet && n <= 8) {
        print_matrix("A", a, n, ld);
        print_matrix("B", b, n, ld);
    } else if (!quiet) {
        printf("Matrix contents omitted because n > 8.\n");
    }

    MatrixResult result = compute(&input, NULL, NULL);

    printf("Status: %s\n", status_name(result.status));

    if (result.status == LAB_OK) {
        printf("trace(A)   = %" PRId64 "\n", result.trace_a);
        printf("trace(A*B) = ");
        print_int128(result.trace_ab);
        putchar('\n');
    }

    free(a);
    free(b);

    return result.status == LAB_OK ? 0 : 1;
}
