/* njMultiMatrix on SH4ZAM. make dc compiles this in place of
 * sdk/ninja/njMultiMatrix.c */
#include <ninja.h>

/* md = ms * md in memory, by four FTRVs in XMTRX. XMTRX takes ms transposed,
 * and each FTRV transforms a column of md. so each float is the shipped
 * body's FIPR FV8,FV0: md's column is the multiplicand, as FV8 is, and ms's
 * row the operand FTRV recodes, as FIPR recodes FV0. ms is read whole before
 * md is written, so the two may overlap. the current matrix waits on the
 * stack meanwhile. it is out of line so that the null md's path makes no
 * frame for the current matrix */
static void __attribute__((noinline)) multiply_into(NJS_MATRIX *md,
                                                    NJS_MATRIX *ms)
{
    shz_mat4x4_t current;

    shz_xmtrx_store_4x4(&current);
    shz_xmtrx_load_transpose_unaligned_4x4(*ms);
    shz_xmtrx_apply_transpose_unaligned_4x4(*md);
    shz_xmtrx_store_transpose_unaligned_4x4(*md);
    shz_xmtrx_load_4x4(&current);
}

/* md = ms * md, for row-major matrices. a null md selects the current matrix,
 * in XMTRX. ms is read whole before md is written, so the two may overlap */
void njMultiMatrix(NJS_MATRIX *md, NJS_MATRIX *ms)
{
    if (md != NULL) {
        multiply_into(md, ms);
        return;
    }
    /* where ms lies off 8, SH4ZAM's apply loads ms by an asm that names only
     * its first float as an input. an empty asm on each side of it names all
     * sixteen. GCC keeps the volatile asms in their order, and a store to ms
     * on its side of the asm that reads it, so on its side of the apply */
    __asm__("" : : "m"(*(const Float(*)[16])ms));
    shz_xmtrx_apply_unaligned_4x4(*ms);
    __asm__("" : : "m"(*(const Float(*)[16])ms));
}

/* the shipped body only returns, so the image can't show what parameters the
 * SDK gave this function. this definition takes none */
void njMultiMatrix_old(void)
{
}
