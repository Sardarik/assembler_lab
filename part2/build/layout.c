#include <stdio.h>
#include <stddef.h>
#include "matrix.h"

int main(void)
{
    printf("sizeof(MatrixInput) = %zu\n", sizeof(MatrixInput));
    printf("a      = %zu\n", offsetof(MatrixInput, a));
    printf("b      = %zu\n", offsetof(MatrixInput, b));
    printf("n      = %zu\n", offsetof(MatrixInput, n));
    printf("rows   = %zu\n", offsetof(MatrixInput, rows));
    printf("cols   = %zu\n", offsetof(MatrixInput, cols));
    printf("tag    = %zu\n", offsetof(MatrixInput, tag));
    printf("ld     = %zu\n", offsetof(MatrixInput, ld));
    return 0;
}
