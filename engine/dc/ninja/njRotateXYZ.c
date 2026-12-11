/* njRotateXYZ on SH4ZAM. make dc compiles this in place of
 * sdk/ninja/njRotateXYZ.c */
#include <ninja.h>

/* turn m in memory. it is out of line so that the null m's path keeps no
 * frame for m */
static void __attribute__((noinline)) turn_rows(NJS_MATRIX *m, Angle angx,
                                                Angle angy, Angle angz)
{
    if (angz != 0) {
        (njRotateZ)(m, angz);
    }
    if (angy != 0) {
        (njRotateY)(m, angy);
    }
    if (angx != 0) {
        (njRotateX)(m, angx);
    }
}

/* set m to Rx * Ry * Rz * m, where Rx rotates by angx about x, Ry by angy
 * about y and Rz by angz about z. a null m selects the current matrix, in
 * XMTRX. zero angles return at once; single non-zero axes take SH4ZAM's
 * single-axis rotation (skipping two FSCAs, 3x3 build and FR12-15 spills;
 * SH4ZAM restores the caller's FR bank via FRCHG); two or three axes take
 * SH4ZAM's fused turn */
void njRotateXYZ(NJS_MATRIX *m, Angle angx, Angle angy, Angle angz)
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
        shz_xmtrx_rotate_zyx_u16((uint16_t)angz, (uint16_t)angy,
                                 (uint16_t)angx);
    }
}
