#include "matrix.h"

#include <stdio.h>

extern int abi_matrix_check(const MatrixInput *input);

int main(void)
{
    int32_t a[] = {1, 2, 3, 4};
    int32_t b[] = {5, 6, 7, 8};

    MatrixInput input = {
        .a = a,
        .b = b,
        .rows = 2,
        .cols = 2,
        .tag = LAB_TAG,
        .ld = 2
    };

    if (abi_matrix_check(&input)) {
        puts("ABI matrix_trace_asm: OK");
        return 0;
    }

    puts("ABI matrix_trace_asm: FAIL");
    return 1;
}
