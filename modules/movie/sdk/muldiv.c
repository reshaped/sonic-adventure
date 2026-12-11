/* Sofdec's scaling of one Sint32 by the ratio of two */
#include <sg_xpt.h>

#include "movie/sdk/sfd.h"

/* a * b / c, through a 64-bit product. a result past Sint32's range, or a c
 * of 0, gives the limit toward the result's sign: 0x7fffffff, or 0x80000000.
 * the product is shifted left until its top two bits differ, and c right by
 * the bits the product's high word then lacks, so that the quotient is the
 * shifted high word by the shifted c */
Sint32 UTY_MulAbDivC(Sint32 a, Sint32 b, Sint32 c)
{
    /* the gotos give US's branch layout, which if/else chains do not */
    struct uty_sint64 prod;
    Sint32 hi;
    Uint32 lo;
    Uint32 top;
    Sint32 limit;
    Sint32 i;

    UTY_Dmuls(a, b, &prod);
    hi = prod.hi;
    lo = prod.lo;
    if (UTY_CmpPzSint64(&prod)) {
        top = 0x40000000;
        if (c >= 0) {
            goto positive;
        }
        goto negative;
    } else {
        top = 0x80000000;
        if (c < 0) {
            goto positive;
        }
    }
negative:
    limit = 0x80000000;
    goto shift;
positive:
    limit = 0x7fffffff;
shift:
    i = 0;
    /* @hack spelling: the shift loop as a do-while under its own entry test,
     * which loads the loop's 1 and 32 after i = 0, not 32 first (0x8ced9742
     * to 0x8ced9746); as a for loop, 2 of 80 words differ */
    if (i < 32) {
        do {
            if ((hi & 0xc0000000) == top) {
                break;
            }
            hi <<= 1;
            if ((Sint32)lo < 0) {
                hi |= 1;
            }
            lo <<= 1;
            i++;
        } while (i < 32);
    }
    if (i != 0) {
        c >>= 32 - i;
    } else {
        c = 0;
    }
    if (c != 0) {
        limit = hi / c;
    }
    return limit;
}
