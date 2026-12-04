/* njRotate on SH4ZAM. make dc compiles this in place of
 * sdk/ninja/njRotate.c */
#include <ninja.h>

/* turn XMTRX by ang about v, as njRotate turns a matrix. a zero v turns by
 * ang about z, as the shipped body's branches do. otherwise SH4ZAM scales v
 * to unit length by FSRRA, builds the turn from FSCA's sine and cosine, and
 * applies it by three FTRVs. its last FRCHG makes the result XMTRX, so
 * FPSCR's FR comes back flipped. both paths of njRotate call it, so its code
 * lies in the image once */
static void __attribute__((noinline)) turn(const NJS_VECTOR *v, Angle ang)
{
    if (v->x == 0.0F && v->y == 0.0F && v->z == 0.0F) {
        shz_xmtrx_rotate_z_u16((uint16_t)ang);
    } else {
        shz_xmtrx_rotate_u16((uint16_t)ang, v->x, v->y, v->z);
    }
}

/* turn m in memory in XMTRX. the current matrix waits on the stack
 * meanwhile. it is out of line so that the null m's path makes no frame for
 * the current matrix */
static void __attribute__((noinline))
turn_matrix(NJS_MATRIX *m, const NJS_VECTOR *v, Angle ang)
{
    shz_mat4x4_t current;

    shz_xmtrx_store_4x4(&current);
    shz_xmtrx_load_unaligned_4x4(*m);
    turn(v, ang);
    shz_xmtrx_store_unaligned_4x4(*m);
    shz_xmtrx_load_4x4(&current);
}

/* set m to R * m, where R rotates by ang about v. a null m selects the
 * current matrix, in XMTRX. the shipped body takes v as unit length, and
 * scales m where it isn't. SH4ZAM scales v to unit length first. the game's
 * axes are unit vectors: player.c's ground normals, which collision scales
 * by FSRRA or turns from (0, 1, 0), and njRollCameraInterest's view
 * directions, which njPointCameraInterest scales by FSRRA. a zero v turns by
 * ang about z in both. where v isn't zero, this returns with FPSCR's FR
 * flipped */
void njRotate(NJS_MATRIX *m, NJS_VECTOR *v, Angle ang)
{
    if (m != NULL) {
        turn_matrix(m, v, ang);
    } else {
        turn(v, ang);
    }
}
