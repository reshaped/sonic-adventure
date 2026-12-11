#include <ninja.h> /* NOLINT(misc-include-cleaner) */

#ifdef DREAMCAST
#ifdef NONMATCHING
/* faster: C+SH4ZAM body using shz_xmtrx_transform_point3 and FSRRA reciprocal
 * replaces the SHC inline-asm FDIV/FIPR implementation */
void njProjectScreen(NJS_MATRIX *m, NJS_POINT3 *p3, NJS_POINT2 *p2)
{
    shz_vec3_t pt;
    Float inv_z;
    Float dist_inv_z;

    if (m == NULL) {
        pt = shz_xmtrx_transform_point3(zam_load_vec3(p3));
    } else if (((uintptr_t)m & 7U) == 0) {
        pt = shz_mat4x4_transform_vec4_sh4((const shz_mat4x4_t *)m,
                                           zam_load_vec4(p3, 1.0F))
                 .xyz;
    } else {
        const Float *mat = *m;
        Float x = p3->x;
        Float y = p3->y;
        Float z = p3->z;

        pt.x = (mat[0] * x) + (mat[4] * y) + (mat[8] * z) + mat[12];
        pt.y = (mat[1] * x) + (mat[5] * y) + (mat[9] * z) + mat[13];
        pt.z = (mat[2] * x) + (mat[6] * y) + (mat[10] * z) + mat[14];
    }
    inv_z = pt.z > 0.0F ? shz_invf_fsrra(pt.z) : shz_invf(pt.z);
    dist_inv_z = _nj_screen_.dist * inv_z;
    p2->x = _nj_screen_.cx + (pt.x * dist_inv_z * _nj_scr_aspect_x_);
    p2->y = _nj_screen_.cy + (pt.y * dist_inv_z * _nj_scr_aspect_y_);
}
#else
/* clang-format off */
/* project p3, transformed by m, onto the screen into p2. with x, y and z the
 * transformed point, p2->x = _nj_screen_.cx + _nj_screen_.dist * x / z *
 * _nj_scr_aspect_x_, and p2->y likewise from y and _nj_scr_aspect_y_. a null m
 * selects the current matrix, in XMTRX */
/* @asm operand: fipr-registers, FIPR FV8,FV0 at 0x8c628b2a, 0x8c628b3e and
 * 0x8c628b52 */
#pragma inline_asm(njProjectScreen)
void njProjectScreen(NJS_MATRIX *m, NJS_POINT3 *p3, NJS_POINT2 *p2)
{
        .IMPORT     __nj_scr_aspect_x_
        .IMPORT     __nj_scr_aspect_y_
        .IMPORT     __nj_screen_
        MOV.L       #__nj_screen_,R3
        TST         R4,R4
        BF          ?memory
        FMOV.S      @R5+,FR4
        FLDI1       FR7
        FMOV.S      @R5+,FR5
        FMOV.S      @R5,FR6
        FTRV        XMTRX,FV4
?divide:
        FLDI1       FR7
        FDIV        FR6,FR7
        FMOV.S      @R3,FR2
        FMUL        FR4,FR2
        FMUL        FR7,FR2
        MOV.L       #__nj_scr_aspect_x_,R2
        FMOV.S      @R2,FR1
        FMUL        FR1,FR2
        MOV         #12,R0
        FMOV.S      @(R0,R3),FR1
        FADD        FR1,FR2
        FMOV.S      @R3,FR3
        FMUL        FR5,FR3
        FMUL        FR7,FR3
        MOV.L       #__nj_scr_aspect_y_,R2
        FMOV.S      @R2,FR1
        FMUL        FR1,FR3
        MOV         #16,R0
        FMOV.S      @(R0,R3),FR1
        FADD        FR1,FR3
        MOV         #4,R0
        FMOV.S      FR2,@R6
        RTS
        FMOV.S      FR3,@(R0,R6)
?memory:
        FMOV.S      @R5+,FR8
        FLDI1       FR11
        FMOV.S      @R5+,FR9
        FMOV.S      @R5,FR10
        MOV         #16,R0
        FMOV.S      @R4,FR0
        FMOV.S      @(R0,R4),FR1
        MOV         #32,R0
        FMOV.S      @(R0,R4),FR2
        MOV         #48,R0
        FMOV.S      @(R0,R4),FR3
        FIPR        FV8,FV0
        FMOV.S      FR3,FR4
        MOV         #4,R0
        FMOV.S      @(R0,R4),FR0
        MOV         #20,R0
        FMOV.S      @(R0,R4),FR1
        MOV         #36,R0
        FMOV.S      @(R0,R4),FR2
        MOV         #52,R0
        FMOV.S      @(R0,R4),FR3
        FIPR        FV8,FV0
        FMOV.S      FR3,FR5
        MOV         #8,R0
        FMOV.S      @(R0,R4),FR0
        MOV         #24,R0
        FMOV.S      @(R0,R4),FR1
        MOV         #40,R0
        FMOV.S      @(R0,R4),FR2
        MOV         #56,R0
        FMOV.S      @(R0,R4),FR3
        FIPR        FV8,FV0
        BRA         ?divide
        FMOV.S      FR3,FR6
}
/* clang-format on */
#endif
#endif
