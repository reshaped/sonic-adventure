#include <ninja.h>
#include <sg_xpt.h>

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
