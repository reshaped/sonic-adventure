#include <ninja.h>
#include <sg_xpt.h>

/* the signature ninja.h declares, with attr unread and idata not const */
/* NOLINTNEXTLINE(misc-unused-parameters,readability-non-const-parameter) */
void njLinear(Float *idata, Float *odata, NJS_SPLINE *attr, Float frame)
{
    Float rest = 1.0F - frame;

#ifdef DREAMCAST
#ifdef NONMATCHING
    odata[0] = shz_lerpf(idata[0], idata[3], frame);
    odata[1] = shz_lerpf(idata[1], idata[4], frame);
    odata[2] = shz_lerpf(idata[2], idata[5], frame);
    return;
#endif
#endif
    odata[0] = (idata[0] * rest) + (idata[3] * frame);
    odata[1] = (idata[1] * rest) + (idata[4] * frame);
    odata[2] = (idata[2] * rest) + (idata[5] * frame);
}
