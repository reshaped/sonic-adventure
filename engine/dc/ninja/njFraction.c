/* njFraction on SH4ZAM. make dc compiles this in place of
 * sdk/ninja/njFraction.c, computing the truncated integer part in FracInt and
 * fractional remainder via FTRC/FLOAT for values below 2^23 and exact bit
 * handling for already-integral magnitudes, infinities, NaNs, and -0.0F */
#include <float_bits.h>
#include <ninja.h>

Float FracInt;

Float njFraction(Float n)
{
    uint32_t bits = float_bits(n);
    uint32_t exp = (bits & FLOAT_EXPONENT) >> 23;
    Float whole;
    Float frac;

    if (exp >= 150U) {
        FracInt = n;
        if (float_is_nan(n)) {
            return n;
        }
        return float_from_bits(bits & FLOAT_SIGN);
    }
    whole = shz_truncf(n);
    frac = n - whole;
    FracInt = float_from_bits(float_bits(whole) | (bits & FLOAT_SIGN));
    return frac == 0.0F ? float_from_bits(bits & FLOAT_SIGN) : frac;
}
