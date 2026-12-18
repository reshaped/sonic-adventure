#include <kamui.h>
#include <ninja.h>

void njFadeDisable(void)
{
    _nj_current_ctx_->RenderState = KM_FOGMODE;
    _nj_current_ctx_->FogMode = KM_NOFOG;
    kmProcessVertexRenderState(_nj_current_ctx_);
#ifdef NONMATCHING
    /* Kamui's global parameter isn't built, as njColorBlendingMode says */
#else
    kmSetVertexRenderState(_nj_current_ctx_);
#endif
}
