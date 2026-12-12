#include <stdint.h>
#include <stdio.h>
#include <valgrind/callgrind.h>

#ifndef TARGET
#error "TARGET must be defined"
#endif

#ifndef INPUT_VALUE
#define INPUT_VALUE 0xFFFFFFFFu
#endif

extern uint32_t TARGET(uint32_t);

int main(void)
{
    volatile uint32_t input = INPUT_VALUE;

    CALLGRIND_ZERO_STATS;
    CALLGRIND_START_INSTRUMENTATION;

    uint32_t result = TARGET(input);

    CALLGRIND_STOP_INSTRUMENTATION;

    printf("Input: 0x%08X\n", input);
    printf("Result: %u\n", result);

    return 0;
}
