#define _GNU_SOURCE

#include "matrix.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <unistd.h>

typedef struct {
    void *mapping;
    size_t mapping_size;
    int32_t *data;
} GuardedArray;

static GuardedArray make_guarded_array(size_t count)
{
    long page_size = sysconf(_SC_PAGESIZE);
    assert(page_size > 0);

    size_t page = (size_t)page_size;
    assert(count > 0);
    assert(count <= page / sizeof(int32_t));

    void *mapping = mmap(
        NULL,
        page * 2,
        PROT_READ | PROT_WRITE,
        MAP_PRIVATE | MAP_ANONYMOUS,
        -1,
        0
    );

    assert(mapping != MAP_FAILED);

    int result = mprotect(
        (char *)mapping + page,
        page,
        PROT_NONE
    );

    assert(result == 0);

    int32_t *data = (int32_t *)(
        (char *)mapping + page - count * sizeof(int32_t)
    );

    GuardedArray array = {
        .mapping = mapping,
        .mapping_size = page * 2,
        .data = data
    };

    return array;
}

static void free_guarded_array(GuardedArray *array)
{
    assert(munmap(array->mapping, array->mapping_size) == 0);
}

int main(void)
{
    /*
     * Матрица 2x2 с ld=2.
     * Последний элемент расположен непосредственно перед
     * защищённой страницей.
     */
    GuardedArray a = make_guarded_array(4);
    GuardedArray b = make_guarded_array(4);

    a.data[0] = 1;
    a.data[1] = 2;
    a.data[2] = 3;
    a.data[3] = 4;

    b.data[0] = 5;
    b.data[1] = 6;
    b.data[2] = 7;
    b.data[3] = 8;

    MatrixInput input = {
        .a = a.data,
        .b = b.data,
        .rows = 2,
        .cols = 2,
        .tag = LAB_TAG,
        .ld = 2
    };

    MatrixResult result = matrix_trace_asm(&input, NULL, NULL);

    assert(result.status == LAB_OK);
    assert(result.trace_a == 5);
    assert(result.trace_ab == 69);

    puts("Guard page at matrix boundary: OK");

    free_guarded_array(&a);
    free_guarded_array(&b);

    /*
     * Проверяем stride: полезные элементы матрицы находятся
     * перед защищённой страницей, а padding отсутствует
     * после последней строки.
     */
    GuardedArray c = make_guarded_array(6);
    GuardedArray d = make_guarded_array(6);

    c.data[0] = 1;
    c.data[1] = 2;
    c.data[2] = 1000;
    c.data[3] = 3;
    c.data[4] = 4;
    c.data[5] = 1000;

    d.data[0] = 5;
    d.data[1] = 6;
    d.data[2] = 1000;
    d.data[3] = 7;
    d.data[4] = 8;
    d.data[5] = 1000;

    MatrixInput strided = {
        .a = c.data,
        .b = d.data,
        .rows = 2,
        .cols = 2,
        .tag = LAB_TAG,
        .ld = 3
    };

    result = matrix_trace_asm(&strided, NULL, NULL);

    assert(result.status == LAB_OK);
    assert(result.trace_a == 5);
    assert(result.trace_ab == 69);

    puts("Guard page with row stride: OK");

    free_guarded_array(&c);
    free_guarded_array(&d);

    puts("\nAll guard page tests passed.");

    return 0;
}
