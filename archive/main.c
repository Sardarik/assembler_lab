#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>

extern uint32_t popcount_recursive(uint32_t x);

int main(void)
{
    const uint32_t tests[] = {
        0,
        1,
        13,
        255,
        UINT32_MAX,
        UINT32_C(0x80000000),
        UINT32_C(0xAAAAAAAA)
    };

    const uint32_t expected[] = {
        0, 1, 3, 8, 32, 1, 16
    };

    size_t count = sizeof(tests) / sizeof(tests[0]);
    int failed = 0;

    for (size_t i = 0; i < count; ++i) {
        uint32_t result = popcount_recursive(tests[i]);

        printf("x = 0x%08" PRIX32
               ", result = %" PRIu32
               ", expected = %" PRIu32,
               tests[i], result, expected[i]);

        if (result == expected[i]) {
            printf(" [OK]\n");
        } else {
            printf(" [FAIL]\n");
            failed = 1;
        }
    }

    return failed ? 1 : 0;
}
