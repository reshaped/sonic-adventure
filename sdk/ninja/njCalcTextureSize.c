/* the bytes a texture takes in texture memory, from its size and type */
#include <kamui.h>
#include <ninja.h>
#include <sg_xpt.h>

#include "ninja/njpvr.h"

/* njTexLoad.c's tables, indexed by njCreateTextureSurface's level: 0 for a
 * width of 1024, and 7 for 8 */
extern Uint32 _nj_ImageByteSize[12];
extern Uint32 _nj_SVQCodeBookSize[8];
extern Uint32 _nj_SVQCodeBookSizeMM[8];

/* the bytes of a VQ texture's codebook */
#define VQ_CODEBOOK 0x800

/* the bytes a texture of nWidth by nHeight texels and nTextureType's
 * NJD_TEXFMT_TYPE_MASK category takes, as njCreateTextureSurface sizes its
 * surface. a mipmapped one is square, of side nWidth. a width that isn't a
 * power of two from 8 to 1024, or a category it doesn't know, gives 0 */
Uint32 njCalcTextureSize(Uint32 nWidth, Uint32 nHeight, Uint32 nTextureType)
{
    Sint32 level;
    Uint32 type;

    switch (nWidth) {
    case 8:
        level = 7;
        break;
    case 16:
        level = 6;
        break;
    case 32:
        level = 5;
        break;
    case 64:
        level = 4;
        break;
    case 128:
        level = 3;
        break;
    case 256:
        level = 2;
        break;
    case 512:
        level = 1;
        break;
    case 1024:
        level = 0;
        break;
    default:
        return 0;
        break;
    }
    type = nTextureType & NJD_TEXFMT_TYPE_MASK;
    /* @hack redundant: a break after five of the returns below and after the
     * first switch's default, which never run but send those cases through
     * the shared return of R2 at 0x8c608fbc and leave the VQ_MM and
     * SMALLVQ_MM cases' delay slots empty (0x8c608f60, 0x8c608f74); without
     * them, the function is 4 bytes short and 120 of 146 instructions are the
     * same */
    switch (type) {
    case KM_TEXTURE_TWIDDLED:
    case KM_TEXTURE_TWIDDLED_RECTANGLE:
    case KM_TEXTURE_RECTANGLE:
    case KM_TEXTURE_STRIDE:
        return nWidth * nHeight * 2;
    case KM_TEXTURE_TWIDDLED_MM:
        return _nj_ImageByteSize[level];
    case KM_TEXTURE_VQ:
        return (nWidth * nHeight >> 2) + VQ_CODEBOOK;
        break;
    case KM_TEXTURE_SMALLVQ:
        return _nj_SVQCodeBookSize[level] + (nWidth * nHeight >> 2);
        break;
    case KM_TEXTURE_VQ_MM:
        return ((_nj_ImageByteSize[level] + NJD_PVR_MM_DUMMYBYTE) >> 3) +
               VQ_CODEBOOK;
        break;
    case KM_TEXTURE_SMALLVQ_MM:
        return ((_nj_ImageByteSize[level] + NJD_PVR_MM_DUMMYBYTE) >> 3) +
               _nj_SVQCodeBookSizeMM[level];
    case KM_TEXTURE_PALETTIZE4:
        return nWidth * nHeight >> 1;
        break;
    case KM_TEXTURE_PALETTIZE4_MM:
        return (_nj_ImageByteSize[level] + NJD_PVR_MM_DUMMYBYTE) >> 2;
    case KM_TEXTURE_PALETTIZE8:
        return nWidth * nHeight;
        break;
    case KM_TEXTURE_PALETTIZE8_MM:
        return (_nj_ImageByteSize[level] + NJD_PVR_MM_DUMMYBYTE) >> 1;
    }
    return 0;
}
