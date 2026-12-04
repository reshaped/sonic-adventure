/* njSetMatrix on SH4ZAM. make dc compiles this in place of
 * sdk/ninja/njSetMatrix.c */
#include <ninja.h>
#include <sh4zam/shz_mem.h>

/* md = ms. a null md selects the current matrix, in XMTRX. its load tests
 * ms's alignment as it runs, as njPushMatrix's does (ninja_zam.h). SH4ZAM's
 * shz_memcpy4_16 copies ms to md by words, four at a time, in R0 to R3 */
void njSetMatrix(NJS_MATRIX *md, NJS_MATRIX *ms)
{
    if (md == NULL) {
        shz_xmtrx_load_unaligned_4x4(*ms);
    } else {
        shz_memcpy4_16(*md, *ms);
    }
}
