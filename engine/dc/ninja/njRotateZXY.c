/* njRotateZXY on SH4ZAM. make dc compiles this in place of
 * sdk/ninja/njRotateZXY.c */
#include <ninja.h>

/* turn m in memory. it is out of line so that the null m's path keeps no
 * frame for m */
static void __attribute__((noinline)) turn_rows(NJS_MATRIX *m, Angle angx,
                                                Angle angy, Angle angz)
{
    if (angy != 0) {
        njRotateY(m, angy);
    }
    if (angx != 0) {
        njRotateX(m, angx);
    }
    if (angz != 0) {
        njRotateZ(m, angz);
    }
}

/* set m to Rz * Rx * Ry * m, where Rz rotates by angz about z, Rx by angx
 * about x and Ry by angy about y. a null m selects the current matrix, in
 * XMTRX, which SH4ZAM turns by all three at once. three FSCAs give the
 * turns, and three FTRVs apply their product. its last FRCHG makes the
 * result XMTRX, so this returns with FPSCR.FR flipped. where all three
 * angles are 0, XMTRX stays as it is and FR as it was */
void njRotateZXY(NJS_MATRIX *m, Angle angx, Angle angy, Angle angz)
{
    if (m != NULL) {
        turn_rows(m, angx, angy, angz);
    } else if ((angx | angy | angz) != 0) {
        shz_xmtrx_rotate_yxz_u16((uint16_t)angy, (uint16_t)angx,
                                 (uint16_t)angz);
    }
}
