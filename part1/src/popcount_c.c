#include <stdint.h>

uint32_t popcount_c(uint32_t x)
{
    uint32_t count = 0;

    for (unsigned i = 0; i < 32; ++i) {
        count += x & 1u;
        x >>= 1;
    }

    return count;
}
