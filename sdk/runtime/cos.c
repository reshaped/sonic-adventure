#include <errno.h>
#include <math.h>
#ifdef DREAMCAST
#ifdef NONMATCHING
#include <float_bits.h>
#include <sh4zam/shz_trig.h>
#endif
#endif

extern float _in_coss(float x);

double cos(double x)
{
    double result;

#ifdef DREAMCAST
#ifdef NONMATCHING
    /* restrict the FSCA fast path to angles whose radian-to-u16 phase stays
     * well inside FTRC's signed 32-bit range */
    if (float_is_finite((float)x) && shz_fabsf((float)x) <= 65536.0F) {
        return shz_cosf((float)x);
    }
#endif
#endif
    result = _in_coss(x);
    /* under -fpu=single a double is a float, one unsigned long wide. a NaN
     * result sets errno to EDOM, and an infinite one ERANGE */
    /* @hack type: result's bits read through its address, which SHC forms from
     * R15 for each read (MOV R15,R3 at 0x8c126cbe, MOV R15,R2 at 0x8c126ccc);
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
