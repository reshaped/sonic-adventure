#include <kamui.h>
#include <ninja.h>
#include <sg_xpt.h>

#if REGION > REGION_JAPAN
#include "ninja/njtexmem.h"

#endif
/* palettized records with the same global index share one surface, which is
 * freed only when the last of them is released. while others share it,
 * releasing a record drops one of its users, and frees the record at its last
 * user but not the surface. a shared record that is also TEXMEM_CACHED is left
 * as it is */
#if REGION <= REGION_JAPAN
Sint32 njReleaseTextureLN(Uint32 texaddr)
{
    NJS_TEXMEMLIST *tex = (NJS_TEXMEMLIST *)texaddr;
    Uint32 i;
    Sint32 sharing;
    Sint32 palette;

    if (tex->texaddr & TEXMEM_LOADED) {
        palette = njCheckPaletteType((tex->texinfo.texsurface.Type >> 16) &
                                     NJD_TEXFMT_TYPE_MASK);
        if (palette != 1) {
            if (tex->count != 0) {
                tex->count--;
            }
            if (tex->count == 0) {
                kmFreeTexture((PKMSURFACEDESC)&tex->texinfo.texsurface);
                tex->texaddr &= ~TEXMEM_LOADED;
                if (_nj_current_texture == tex->globalIndex) {
                    _nj_current_texture = -1;
                }
                if (tex->texaddr == 0) {
                    njFreeTexMemList(tex);
                }
            }
        } else {
            sharing = 0;
            for (i = 0; i < _nj_texmemsize; i++) {
                if (_nj_texmemlist[i].globalIndex == tex->globalIndex) {
                    sharing++;
                }
            }
            if (sharing > 1) {
                if (!(tex->texaddr & TEXMEM_CACHED)) {
                    tex->count--;
                    if (tex->count == 0) {
                        tex->texaddr &= ~TEXMEM_LOADED;
                        njFreeTexMemList(tex);
                    }
                }
            } else {
                tex->count--;
                if (tex->count == 0) {
                    kmFreeTexture((PKMSURFACEDESC)&tex->texinfo.texsurface);
                    tex->texaddr &= ~TEXMEM_LOADED;
                    if (!(tex->texaddr & TEXMEM_CACHED)) {
                        njFreeTexMemList(tex);
                    }
                }
            }
        }
    } else {
        _nj_texerr_.texerr = NJD_TEXERR_OTHER;
        return -1;
    }
    return 1;
}
#else
Sint32 njReleaseTextureLN(Uint32 texaddr)
{
    /* @hack spelling: texaddr cast to the record at each use, which loads
     * _nj_texmemlist into R0 and _nj_texmemsize into R7 for the sharing loop
     * (0x8c64de22, 0x8c64de2a); through a tex local holding the cast, 2 of
     * 124 words differ */
    Uint32 i;
    Sint32 sharing;
    Sint32 palette;

    if (((NJS_TEXMEMLIST *)texaddr)->texaddr & TEXMEM_LOADED) {
        palette = njCheckPaletteType(
            (((NJS_TEXMEMLIST *)texaddr)->texinfo.texsurface.Type >> 16) &
            NJD_TEXFMT_TYPE_MASK);
        if (palette != 1) {
            if (((NJS_TEXMEMLIST *)texaddr)->count != 0) {
                ((NJS_TEXMEMLIST *)texaddr)->count--;
            }
            if (((NJS_TEXMEMLIST *)texaddr)->count == 0) {
                kmFreeTexture((PKMSURFACEDESC) &
                              ((NJS_TEXMEMLIST *)texaddr)->texinfo.texsurface);
                ((NJS_TEXMEMLIST *)texaddr)->texaddr &= ~TEXMEM_LOADED;
                if (_nj_current_texture ==
                    ((NJS_TEXMEMLIST *)texaddr)->globalIndex) {
                    _nj_current_texture = -1;
                }
                if (((NJS_TEXMEMLIST *)texaddr)->texaddr == 0) {
                    njFreeTexMemList((NJS_TEXMEMLIST *)texaddr);
                }
            }
        } else {
            sharing = 0;
            for (i = 0; i < _nj_texmemsize; i++) {
                if (_nj_texmemlist[i].globalIndex ==
                    ((NJS_TEXMEMLIST *)texaddr)->globalIndex) {
                    sharing++;
                }
            }
            if (sharing > 1) {
                if (!(((NJS_TEXMEMLIST *)texaddr)->texaddr & TEXMEM_CACHED)) {
                    ((NJS_TEXMEMLIST *)texaddr)->count--;
                    if (((NJS_TEXMEMLIST *)texaddr)->count == 0) {
                        ((NJS_TEXMEMLIST *)texaddr)->texaddr &= ~TEXMEM_LOADED;
                        njFreeTexMemList((NJS_TEXMEMLIST *)texaddr);
                    }
                }
            } else {
                ((NJS_TEXMEMLIST *)texaddr)->count--;
                if (((NJS_TEXMEMLIST *)texaddr)->count == 0) {
                    kmFreeTexture(
                        (PKMSURFACEDESC) &
                        ((NJS_TEXMEMLIST *)texaddr)->texinfo.texsurface);
                    ((NJS_TEXMEMLIST *)texaddr)->texaddr &= ~TEXMEM_LOADED;
                    if (!(((NJS_TEXMEMLIST *)texaddr)->texaddr &
                          TEXMEM_CACHED)) {
                        njFreeTexMemList((NJS_TEXMEMLIST *)texaddr);
                    }
                }
            }
        }
    } else if (!(((NJS_TEXMEMLIST *)texaddr)->texaddr & TEXMEM_CACHED) &&
               ((NJS_TEXMEMLIST *)texaddr)->globalIndex != TEXMEM_FREE) {
        njFreeTexMemList((NJS_TEXMEMLIST *)texaddr);
    } else {
        _nj_texerr_.texerr = NJD_TEXERR_OTHER;
        return -1;
    }
    return 1;
}
#endif

Sint32 njReleaseTextureNum(Uint32 n)
{
    Sint32 result;

    result = njReleaseTextureLN(_nj_current_texlist->textures[n].texaddr);
    if (result < 0) {
        _nj_texerr_.n = n;
    }
    return result;
}
