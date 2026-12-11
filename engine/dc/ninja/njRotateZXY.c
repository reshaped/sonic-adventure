/* njRotateZXY on SH4ZAM. make dc compiles this in place of
 * sdk/ninja/njRotateZXY.c */
#include <ninja.h>

/* turn m in memory. it is out of line so that the null m's path keeps no
 * frame for m */
static void __attribute__((noinline)) turn_rows(NJS_MATRIX *m, Angle angx,
                                                Angle angy, Angle angz)
{
    if (angy != 0) {
        (njRotateY)(m, angy);
    }
    if (angx != 0) {
        (njRotateX)(m, angx);
    }
    if (angz != 0) {
        (njRotateZ)(m, angz);
    }
}

/* set m to Rz * Rx * Ry * m, where Rz rotates by angz about z, Rx by angx
 * about x and Ry by angy about y. a null m selects the current matrix, in
 * XMTRX. zero angles return at once; single non-zero axes take SH4ZAM's
 * single-axis rotation (skipping two FSCAs, 3x3 build and FR12-15 spills;
 * SH4ZAM restores the caller's FR bank via FRCHG); two or three axes take
 * SH4ZAM's fused turn */
void njRotateZXY(NJS_MATRIX *m, Angle angx, Angle angy, Angle angz)
{
    if (m != NULL) {
        turn_rows(m, angx, angy, angz);
        return;
    }
    if ((angx | angy | angz) == 0) {
        return;
    }
    if ((angx | angz) == 0) {
        shz_xmtrx_rotate_y_u16((uint16_t)angy);
    } else if ((angy | angz) == 0) {
        shz_xmtrx_rotate_x_u16((uint16_t)angx);
    } else if ((angx | angy) == 0) {
        shz_xmtrx_rotate_z_u16((uint16_t)angz);
    } else {
        shz_xmtrx_rotate_yxz_u16((uint16_t)angy, (uint16_t)angx,
                                 (uint16_t)angz);
    }
}
