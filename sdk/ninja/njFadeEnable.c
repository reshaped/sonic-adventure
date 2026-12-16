#include <kamui.h>
#include <ninja.h>

void njFadeEnable(void)
{
    _nj_current_ctx_->RenderState = KM_FOGMODE;
    _nj_current_ctx_->FogMode = KM_FOGTABLE;
    kmProcessVertexRenderState(_nj_current_ctx_);
#ifdef NONMATCHING
    /* Kamui's global parameter isn't built, as njColorBlendingMode says */
#else
    kmSetVertexRenderState(_nj_current_ctx_);
#endif
}
