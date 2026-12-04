/* njInvertMatrix on SH4ZAM. make dc compiles this in place of
 * sdk/ninja/njInvertMatrix.c */
#include <ninja.h>
#include <sh4zam/shz_mem.h>

/* what the shipped body writes to each float of a matrix whose determinant is
 * 0 */
#define SINGULAR 3.4e38F
/* a float's exponent bits, all set for an infinity or a NaN */
#define EXPONENT 0x7f800000U

/* whether f is an infinity or a NaN, by its bits as an integer, which no
 * finite-math flag can fold away */
static inline __attribute__((always_inline)) Bool infinite(Float f)
{
    union {
        Float f;
        Uint32 bits;
    } word;

    word.f = f;
    return (word.bits & EXPONENT) == EXPONENT;
}

/* set *out to *in's inverse and return TRUE, or fill *out with SINGULAR and
 * return FALSE where *in has none. in must hold 0 in m[3], m[7] and m[11],
 * as each matrix Ninja makes from turns, scales and moves does. SH4ZAM's
 * inverse of such a matrix inverts its 3 by 3 part by the adjugate times
 * FSRRA's reciprocal of the determinant's square, signed, and m[15] the same
 * way. a determinant of 0, or one below 2^-63 in size, whose square is 0 to
 * the FPU, gives an infinite reciprocal, so the first float is an infinity or
 * a NaN. an m[15] below 2^-63 in size makes the last one infinite. a
 * determinant or an m[15] past 2^64 in size has a square past the largest
 * float, where the game's rounding toward zero stops, so its reciprocal is
 * 2^-64, too large, and the inverse is wrong though the test passes it. a
 * build without NDEBUG traps on a matrix that holds another float in m[3],
 * m[7] or m[11].
 *
 * SH4ZAM's shz_mat4x4_inverse takes any matrix, but its body lies in SH4ZAM's
 * library, whose C compiles without the game's -fpack-struct=4, and
 * tools/decls.py refuses such a unit in a link. its block-triangular inverse,
 * which it runs for these matrices, compiles here */
static Bool invert(const shz_mat4x4_t *in, shz_mat4x4_t *out)
{
    int i;

    assert(in->elem[3] == 0.0F && in->elem[7] == 0.0F && in->elem[11] == 0.0F);
    shz_mat4x4_inverse_block_triangular(in, out);
    if (!infinite(out->elem[0]) && !infinite(out->elem[15])) {
        return TRUE;
    }
    for (i = 0; i < 16; i++) {
        out->elem[i] = SINGULAR;
    }
    return FALSE;
}

/* invert m in place and return TRUE. where m has no inverse, fill m with
 * 3.4e38 and return FALSE, as the shipped body does where njDetMatrix gives
 * m a determinant of 0. a null m selects the current matrix, in XMTRX. m in
 * memory may lie on 4: the inverse takes a copy by words, and gives one
 * back. SH4ZAM's block-triangular inverse leaves XMTRX as it is */
Bool njInvertMatrix(NJS_MATRIX *m)
{
    shz_mat4x4_t in;
    shz_mat4x4_t out;
    Bool inverted;

    if (m == NULL) {
        shz_xmtrx_store_4x4(&in);
    } else {
        shz_memcpy4_16(in.elem, *m);
    }
    inverted = invert(&in, &out);
    if (m == NULL) {
        shz_xmtrx_load_4x4(&out);
    } else {
        shz_memcpy4_16(*m, out.elem);
    }
    return inverted;
}
