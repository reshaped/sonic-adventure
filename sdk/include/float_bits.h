/* bit-level IEEE-754 single-precision float classification and sign helpers.
 * reading the integer bit pattern stays exact under -ffast-math /
 * -ffinite-math-only, where GCC assumes floats are finite and may delete
 * x != x, __builtin_isinf, or signed-zero checks */
#ifndef FLOAT_BITS_H
#define FLOAT_BITS_H

#include <stdint.h>

#define FLOAT_SIGN 0x80000000U
#define FLOAT_EXPONENT 0x7f800000U
#define FLOAT_FRACTION 0x007fffffU

static inline uint32_t float_bits(float x)
{
    union {
        float value;
        uint32_t bits;
    } word = {x};

    return word.bits;
}

static inline float float_from_bits(uint32_t bits)
{
    union {
        uint32_t bits;
        float value;
    } word = {bits};

    return word.value;
}

/* TRUE where x is a NaN: all exponent bits set and a nonzero fraction */
static inline int float_is_nan(float x)
{
    return (float_bits(x) & ~FLOAT_SIGN) > FLOAT_EXPONENT;
}

/* TRUE where x is +infinity or -infinity */
static inline int float_is_inf(float x)
{
    return (float_bits(x) & ~FLOAT_SIGN) == FLOAT_EXPONENT;
}

/* TRUE where x is neither NaN nor infinite */
static inline int float_is_finite(float x)
{
    return (float_bits(x) & FLOAT_EXPONENT) != FLOAT_EXPONENT;
}

/* TRUE where x's IEEE-754 sign bit is set (including -0.0F) */
static inline int float_sign_bit(float x)
{
    return (float_bits(x) & FLOAT_SIGN) != 0;
}

#endif
