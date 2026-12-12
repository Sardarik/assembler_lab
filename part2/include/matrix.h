#ifndef MATRIX_H
#define MATRIX_H

#include <stdint.h>
#include <stddef.h>

#define LAB_TAG 17

typedef enum {
    LAB_OK = 0,
    LAB_EEMPTY = 1,
    LAB_EOVERFLOW = 2,
    LAB_EBADARG = 3
} LabStatus;

typedef struct {
    const int32_t *a;
    const int32_t *b;
    size_t rows;
    size_t cols;
    uint64_t tag;
    size_t ld;
} MatrixInput;

typedef struct {
    LabStatus status;
    int64_t trace_a;
    __int128 trace_ab;
} MatrixResult;

typedef void (*ProgressCallback)(
    size_t done,
    size_t total,
    void *ctx
);

MatrixResult matrix_trace_ref(
    const MatrixInput *input,
    ProgressCallback callback,
    void *ctx
);

MatrixResult matrix_trace_asm(
    const MatrixInput *input,
    ProgressCallback callback,
    void *ctx
);

MatrixResult matrix_trace_inline(
    const MatrixInput *input,
    ProgressCallback callback,
    void *ctx
);

#endif
