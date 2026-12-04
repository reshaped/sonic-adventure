#include <errno.h>
#include <mathf.h>
#ifdef DREAMCAST
#ifdef NONMATCHING
#include <float_bits.h>
#include <sh4zam/shz_scalar.h>
#endif
#endif

extern float _in_pows(float x, float y);

float powf(float x, float y)
{
    float result;

#ifdef DREAMCAST
#ifdef NONMATCHING
    if (float_is_finite(x) && float_is_finite(y)) {
        if (y == 2.0F) {
            return x * x;
        }
        if (y == 0.0F) {
            return 1.0F;
        }
        if (y == 1.0F) {
            return x;
        }
        if (y >= -1024.0F && y <= 1024.0F) {
            int n = (int)y;

            if ((float)n == y && (x != 0.0F || n > 0)) {
                return shz_powif(x, n);
            }
        }
    }
#endif
#endif
    result = _in_pows(x, y);
    /* a NaN result sets errno to EDOM, and an infinite one ERANGE */
    /* @hack type: result's bits read through its address, which SHC forms from
     * R15 for each read (MOV R15,R3 at 0x8c11a656, MOV R15,R2 at 0x8c11a664);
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
