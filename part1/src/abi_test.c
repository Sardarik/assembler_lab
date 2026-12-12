#include <stdint.h>
#include <stdio.h>

extern int abi_check(uint32_t x);

int main(void)
{
    if (abi_check(UINT32_MAX)) {
        printf("ABI callee-saved registers: OK\n");
        return 0;
    }

    printf("ABI callee-saved registers: FAIL\n");
    return 1;
}
