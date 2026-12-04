/* kernels that stand in for a turn window. a window pushes the unit matrix,
 * and may move it by njTranslateV. it turns the matrix by one or more of
 * njRotateX, njRotateY and njRotateZ (or TURN(...)), each with a null matrix.
 * it then transforms one vector by njCalcVector, or one point by njCalcPoint,
 * and pops. a kernel does the same by SH4ZAM's one-off rotations, and leaves
 * XMTRX and the matrix stack alone. Each caller supplies three contiguous
 * floats per vector, and out may alias any input.
 *
 * tools/windows.py --check verifies each guarded window and each call of a
 * kernel. a source includes this header as "engine/dc/turn.h" under
 * #ifdef DREAMCAST / #ifdef NONMATCHING. */
#ifndef DC_TURN_H
#define DC_TURN_H

#include <stdint.h>

/* in turned about one axis by ang: njRotateX, njRotateY or njRotateZ, then
 * njCalcVector */
void zam_vec3_turn_x(int32_t ang, const float *in, float *out);
void zam_vec3_turn_y(int32_t ang, const float *in, float *out);
void zam_vec3_turn_z(int32_t ang, const float *in, float *out);

/* in turned about y by y, then about x by x, then about z by z. the window
 * turns by njRotateZ, njRotateX and njRotateY in that order */
void zam_vec3_turn_yxz(int32_t x, int32_t y, int32_t z, const float *in,
                       float *out);
/* in turned about z by z, then about x by x, then about y by y. the window
 * turns by njRotateY, njRotateX and njRotateZ in that order */
void zam_vec3_turn_zxy(int32_t x, int32_t y, int32_t z, const float *in,
                       float *out);

/* pos plus offset turned about y by ang. the window calls njTranslateV and
 * njRotateY on the unit matrix, then njCalcPoint */
void zam_vec3_place_y(const float *pos, int32_t ang, const float *offset,
                      float *out);

/* pos plus offset turned about x by x, then about y by y, then about z by z.
 * the window moves the unit matrix by pos, turns by njRotateZ, njRotateY and
 * njRotateX in that order, then reads by njCalcPoint */
void zam_vec3_place_xyz(const float *pos, int32_t x, int32_t y, int32_t z,
                        const float *offset, float *out);

/* pos plus offset turned about y by y, then about x by x, then about z by z.
 * the window moves the unit matrix by pos, turns by njRotateZ, njRotateX and
 * njRotateY in that order, then reads by njCalcPoint */
void zam_vec3_place_yxz(const float *pos, int32_t x, int32_t y, int32_t z,
                        const float *offset, float *out);

#endif
