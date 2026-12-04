/* njFraction on SH4ZAM. make dc compiles this in place of
 * sdk/ninja/njFraction.c, computing the truncated integer part in FracInt and
 * fractional remainder via FTRC/FLOAT instead of calling software modff */
#include <ninja.h>

Float FracInt;

Float njFraction(Float n)
{
    Float whole = shz_truncf(n);

    FracInt = whole;
    return n - whole;
}
