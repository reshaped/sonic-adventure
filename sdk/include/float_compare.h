/* the port's float compare. not_greater(a, b) is C's !(a > b): TRUE where a
 * isn't greater than b, and where either is a NaN, as the shipped code's
 * FCMP/GT and branch test it. the non-matching code alone includes this */
#ifndef FLOAT_COMPARE_H
#define FLOAT_COMPARE_H

#include <sg_xpt.h>

#ifdef DREAMCAST
/* under config/gcc.mk's flags GCC compiles C's !(a > b) to a call of
 * libgcc's __unordsf2 and then FCMP/GT. FCMP/GT alone gives it: its T is
 * clear where a isn't greater than b and where either is a NaN. so this runs
 * the one FCMP/GT, and GCC branches on T or moves it, as for C's a > b. the
 * register variable puts the output in T, which no constraint alone gives an
 * asm. FCMP/GT changes T and FPSCR's flags as the FCMP/GT GCC writes for
 * a > b does, so the asm isn't volatile: GCC may drop or merge it as it
 * would that compare */
static inline __attribute__((always_inline)) Bool not_greater(Float a, Float b)
{
    register Bool greater __asm__("t");

    __asm__("fcmp/gt %2,%1" : "=t"(greater) : "f"(a), "f"(b));
    return !greater;
}
#else
/* a host's compare: C's own */
#define not_greater(a, b) (!((a) > (b)))
#endif

#endif
