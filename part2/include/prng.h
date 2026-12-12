#ifndef PRNG_H
#define PRNG_H

#include <stdint.h>

/* Следующее значение SplitMix64. */
static inline uint64_t splitmix64_next(uint64_t *state)
{
    uint64_t z = (*state += UINT64_C(0x9E3779B97F4A7C15));

    z = (z ^ (z >> 30)) * UINT64_C(0xBF58476D1CE4E5B9);
    z = (z ^ (z >> 27)) * UINT64_C(0x94D049BB133111EB);

    return z ^ (z >> 31);
}

/*
 * Равномерное случайное число в диапазоне [min, max].
 * Используется rejection sampling, чтобы избежать смещения
 * распределения при сведении к диапазону.
 */
static inline int32_t splitmix64_i32(
    uint64_t *state,
    int32_t min,
    int32_t max
)
{
    uint64_t range = (uint64_t)((int64_t)max - (int64_t)min) + 1;
    uint64_t threshold = (uint64_t)(-range) % range;
    uint64_t value;

    do {
        value = splitmix64_next(state);
    } while (value < threshold);

    return (int32_t)((int64_t)min + (int64_t)(value % range));
}

#endif
