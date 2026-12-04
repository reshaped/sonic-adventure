#include <ninja.h>
#include <sg_xpt.h>
#ifdef DREAMCAST
#ifdef NONMATCHING
#include <float_bits.h>
#endif
#endif

/* clip the line between in's two points at the near plane into out. a point
 * whose z is at or above _nj_near_clip_ is kept. where the points lie on
 * opposite sides of the plane, the crossing goes in out[0] and the kept point
 * in out[1]. the crossing's color is interpolated, and under NJD_USE_TEXTURE
 * its texture coordinates too. where there is no crossing, each kept point
 * goes in out at its index in in. a kept point's texture coordinates are
 * copied wherever out->tex is not null. a point on the plane makes no
 * crossing: with the other point below the plane, out keeps what it held at
 * that other point's index. returns 0, writing nothing, when both points lie
 * below the plane, else 2 */
Int njNearClippingLine(NJS_POINT3COL *in, NJS_POINT3COL *out, Uint32 attr)
{
    Int cut = 0;
    Float t;

#ifdef DREAMCAST
#ifdef NONMATCHING
    /* this side moves each of the crossing's numbers from in's point 1
     * toward its point 0 by SH4ZAM's shz_lerpf, t * (b - a) + a, the product
     * and sum below. it keeps the points and repairs the unwritten end as
     * below. make dc's >= may hold for a NaN, as SHC's does, so it tests a
     * NaN z apart, and keeps no line with one. t's divisor is the line's
     * change in z, of either sign. a crossing's two zs lie either side of
     * the near clip, 1 or more, so the change is half an ulp of the clip or
     * more in size, and below 2^64 for zs below 2^63. so SH4ZAM's shz_divf,
     * FSRRA of its square with its sign put back, gives t within 2^-20. z takes
     * the clip itself, so that moves the crossing's other numbers alone,
     * each by 2^-20 of its change from point 1 to the crossing, in a line
     * that only draws */
    if ((in->p[1].z - _nj_near_clip_) * (in->p[0].z - _nj_near_clip_) < 0.0F) {
        t = shz_divf(_nj_near_clip_ - in->p[1].z, in->p[0].z - in->p[1].z);
        out->p[0].x = shz_lerpf(in->p[1].x, in->p[0].x, t);
        out->p[0].y = shz_lerpf(in->p[1].y, in->p[0].y, t);
        out->p[0].z = _nj_near_clip_;
        if (attr & NJD_USE_TEXTURE) {
            out->tex[0].tex.u =
                shz_lerpf(in->tex[1].tex.u, in->tex[0].tex.u, t);
            out->tex[0].tex.v =
                shz_lerpf(in->tex[1].tex.v, in->tex[0].tex.v, t);
        }
        out->col[0].argb.a = shz_lerpf(in->col[1].argb.a, in->col[0].argb.a, t);
        out->col[0].argb.r = shz_lerpf(in->col[1].argb.r, in->col[0].argb.r, t);
        out->col[0].argb.g = shz_lerpf(in->col[1].argb.g, in->col[0].argb.g, t);
        out->col[0].argb.b = shz_lerpf(in->col[1].argb.b, in->col[0].argb.b, t);
        cut = 1;
    }
    if (in->p[0].z >= _nj_near_clip_) {
        out->p[cut].x = in->p[0].x;
        out->p[cut].y = in->p[0].y;
        out->p[cut].z = in->p[0].z;
        if (out->tex != NULL) {
            out->tex[cut].tex.u = in->tex[0].tex.u;
            out->tex[cut].tex.v = in->tex[0].tex.v;
        }
        out->col[cut].color = in->col[0].color;
    }
    if (in->p[1].z >= _nj_near_clip_) {
        out->p[1].x = in->p[1].x;
        out->p[1].y = in->p[1].y;
        out->p[1].z = in->p[1].z;
        if (out->tex != NULL) {
            out->tex[1].tex.u = in->tex[1].tex.u;
            out->tex[1].tex.v = in->tex[1].tex.v;
        }
        out->col[1].color = in->col[1].color;
    }
    if (float_is_nan(in->p[0].z) || float_is_nan(in->p[1].z) ||
        (!cut &&
         !(in->p[0].z >= _nj_near_clip_ && in->p[1].z >= _nj_near_clip_))) {
        return 0;
    }
    return 2;
#endif
#endif
    if ((in->p[1].z - _nj_near_clip_) * (in->p[0].z - _nj_near_clip_) < 0.0F) {
        t = (_nj_near_clip_ - in->p[1].z) / (in->p[0].z - in->p[1].z);
        out->p[0].x = in->p[1].x + ((in->p[0].x - in->p[1].x) * t);
        out->p[0].y = in->p[1].y + ((in->p[0].y - in->p[1].y) * t);
        out->p[0].z = _nj_near_clip_;
        if (attr & NJD_USE_TEXTURE) {
            out->tex[0].tex.u =
                in->tex[1].tex.u + ((in->tex[0].tex.u - in->tex[1].tex.u) * t);
            out->tex[0].tex.v =
                in->tex[1].tex.v + ((in->tex[0].tex.v - in->tex[1].tex.v) * t);
        }
        out->col[0].argb.a =
            in->col[1].argb.a + ((in->col[0].argb.a - in->col[1].argb.a) * t);
        out->col[0].argb.r =
            in->col[1].argb.r + ((in->col[0].argb.r - in->col[1].argb.r) * t);
        out->col[0].argb.g =
            in->col[1].argb.g + ((in->col[0].argb.g - in->col[1].argb.g) * t);
        out->col[0].argb.b =
            in->col[1].argb.b + ((in->col[0].argb.b - in->col[1].argb.b) * t);
        cut = 1;
    }
    if (in->p[0].z >= _nj_near_clip_) {
        out->p[cut].x = in->p[0].x;
        out->p[cut].y = in->p[0].y;
        out->p[cut].z = in->p[0].z;
        if (out->tex != NULL) {
            out->tex[cut].tex.u = in->tex[0].tex.u;
            out->tex[cut].tex.v = in->tex[0].tex.v;
        }
        out->col[cut].color = in->col[0].color;
    }
    if (in->p[1].z >= _nj_near_clip_) {
        out->p[1].x = in->p[1].x;
        out->p[1].y = in->p[1].y;
        out->p[1].z = in->p[1].z;
        if (out->tex != NULL) {
            out->tex[1].tex.u = in->tex[1].tex.u;
            out->tex[1].tex.v = in->tex[1].tex.v;
        }
        out->col[1].color = in->col[1].color;
    }
    /* @bug uninitialized: a point on the plane is kept but makes no crossing,
     * since the crossing test wants the product below 0 (FCMP/GT at
     * 0x8c668a38) and the keep tests take z at _nj_near_clip_ (0x8c668b7e,
     * 0x8c668be0). with the other point below the plane, one end of out goes
     * unwritten, and the return of 2 has the caller draw it */
#ifdef NONMATCHING
    /* repairs the unwritten end the tag names: this side returns 2 only
     * where it wrote both ends of out, a crossing and a kept point or two
     * kept points. so it keeps no line whose only kept point lies on the
     * plane. nor does it keep one with a NaN z, which no test above orders:
     * no keep takes that point, and the return of 2 would leave its end of
     * out as it was */
    if (!cut &&
        !(in->p[0].z >= _nj_near_clip_ && in->p[1].z >= _nj_near_clip_)) {
        return 0;
    }
#endif
    if (in->p[0].z < _nj_near_clip_ && in->p[1].z < _nj_near_clip_) {
        return 0;
    }
    return 2;
}
