/* what the non-matching code takes with SH4ZAM's headers. it includes
 * sg_xpt.h, and ALWAYS_INLINE with it, ahead of them. it checks GCC's flags
 * and defines the test for system RAM and the macro the helpers share. each
 * of the tree's headers that reads SH4ZAM's includes this one first.
 *
 * XMTRX, XF0 to XF15 as a matrix, is state GCC doesn't see. GCC keeps
 * volatile asms in order among themselves, as it keeps volatile accesses.
 * the tree's C relies on that order for XMTRX. so an asm that reads or
 * writes XMTRX must be volatile. each of SH4ZAM's XMTRX entries that the
 * tree calls runs its asm volatile */
#ifndef ZAM_H
#define ZAM_H
/* sg_xpt.h's enum bool doesn't parse after stdbool.h, which SH4ZAM's headers
 * include, so sg_xpt.h comes first */
#include <sg_xpt.h>
#include <sh4zam/shz_cdefs.h>
#if SHZ_BACKEND != SHZ_SH4
#error "the helpers run SH4ZAM's SH-4 back end, which -m4-single-only selects"
#endif
/* fast-math's -ffinite-math-only lets GCC take a float for never a NaN or an
 * infinity, and delete each test for one. GCC takes that flag alone without
 * defining __FAST_MATH__, so the test reads __FINITE_MATH_ONLY__ too */
#if defined(__FAST_MATH__) || __FINITE_MATH_ONLY__
#error "the port takes no fast-math, which deletes its NaN and infinity tests"
#endif

/* system RAM is area 3. ZAM_SYSTEM_RAM_BITS picks bits 26 to 28 and bit 30 of
 * an address. they hold ZAM_SYSTEM_RAM exactly where the address reaches
 * system RAM through P0 below 0x40000000, P1 or P2. the test of bit 30 refuses
 * P4, and with it system RAM through P3 */
#define ZAM_SYSTEM_RAM_BITS 0x5c000000U
#define ZAM_SYSTEM_RAM 0x0c000000U

/* whether address reaches system RAM, where memcpy and memset let SH4ZAM's
 * copies and sets store by pairs of floats and claim lines by MOVCA.L.
 * elsewhere each stores as its shipped routine does */
static inline Bool zam_in_system_ram(uintptr_t address)
{
    return (address & ZAM_SYSTEM_RAM_BITS) == ZAM_SYSTEM_RAM;
}

/* fail the compile unless zam_##name's type is compatible with name's. a
 * function-like macro of name calls the helper zam_##name in name's place,
 * so the two must agree. name must be declared above */
#define ZAM_ASSERT_COMPATIBLE(name)                                            \
    _Static_assert(__builtin_types_compatible_p(__typeof__(name),              \
                                                __typeof__(zam_##name)))
#endif
