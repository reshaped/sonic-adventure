#include <errno.h>
#include <mathf.h>
#ifdef DREAMCAST
#ifdef NONMATCHING
#include <float_bits.h>
#include <sh4zam/shz_trig.h>
#endif
#endif

extern float _in_asins(float x);

float asinf(float x)
{
    float result;

#ifdef DREAMCAST
#ifdef NONMATCHING
    /* this side returns SH4ZAM's arcsine, within 8e-6 radians of asin's.
     * an x past 1 in size gives pi/2 of x's sign, where the runtime gives a
     * NaN, and errno stays as it was. a NaN x comes back, a NaN as the
     * runtime's is: make dc's >= holds for a NaN, as SHC's does, so
     * shz_asinf would give pi/2 */
    if (float_is_nan(x)) {
        return x;
    }
    return shz_asinf(x);
#endif
#endif
    result = _in_asins(x);
    /* a NaN result sets errno to EDOM, and an infinite one ERANGE */
    /* @hack type: result's bits read through its address, which SHC forms from
     * R15 for each read (MOV R15,R3 at 0x8c11a606, MOV R15,R2 at 0x8c11a614);
     * as a union local, 27 of 29 words differ and the function is 4 bytes
     * shorter */
    if ((*(unsigned long *)&result & 0x7f800000) == 0x7f800000) {
        if (*(unsigned long *)&result & 0x007fffff) {
            errno = EDOM;
        } else {
            errno = ERANGE;
        }
    }
    return result;
}
