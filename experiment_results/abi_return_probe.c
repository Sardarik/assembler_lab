#include "matrix.h"

MatrixResult call_probe(const MatrixInput *input)
{
    return matrix_trace_asm(input, 0, 0);
}
