#include <ninja.h>
#include <sg_xpt.h>

#if REGION <= REGION_JAPAN
Sint32 njReleaseTexture(NJS_TEXLIST *texlist)
{
    Uint32 i;
#ifdef NONMATCHING
    Sint32 result = 1;

    if (texlist == NULL ||
        (texlist->nbTexture != 0 && texlist->textures == NULL)) {
        return -1;
    }
    for (i = 0; i < texlist->nbTexture; i++) {
        if (njReleaseTextureLN(texlist->textures[i].texaddr) < 0) {
            result = -1;
        }
    }
    return result;
#else
    for (i = 0; i < texlist->nbTexture; i++) {
        if (njReleaseTextureLN(texlist->textures[i].texaddr) < 0) {
            return -1;
        }
    }
    return 1;
#endif
}
#else
/* release every texture of texlist. returns 1, or -1 when a release fails;
 * the last texture that fails is recorded in _nj_texerr_ */
Sint32 njReleaseTexture(NJS_TEXLIST *texlist)
{
    Uint32 i;
    Sint32 result = 1;

#ifdef NONMATCHING
    if (texlist == NULL ||
        (texlist->nbTexture != 0 && texlist->textures == NULL)) {
        return -1;
    }
#endif
    for (i = 0; i < texlist->nbTexture; i++) {
        if (njReleaseTextureLN(texlist->textures[i].texaddr) < 0) {
            _nj_texerr_.n = i;
            result = -1;
        }
    }
    return result;
}
#endif
