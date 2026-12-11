#include <ninja.h>
#include <sg_xpt.h>
#ifdef DREAMCAST
#ifdef NONMATCHING
#include <string.h>
#include <sh4zam/shz_mem.h>
#endif
#endif

void njMemCopy4(void *dst, const void *src, Sint32 num)
{
#ifdef DREAMCAST
#ifdef NONMATCHING
    /* this side copies by SH4ZAM's copy of longs, which reaches memory by
     * MOV.L alone, as the shipped loop does. njSetPaletteData copies to the
     * palette's registers through P2 so. the blocks must not overlap, and no
     * caller's do. a num of 0 or less takes the shipped loop, which runs on
     * until the count wraps */
    if (num > 0) {
        shz_memcpy4(dst, src, (size_t)num * sizeof(Uint32));
        return;
    }
#endif
#endif
    do {
        /* @hack redundant: the empty switch on the copied long steers it into
         * R0 rather than R3; without it, 2 of 7 words differ */
        switch (*(Uint32 *)dst = *(const Uint32 *)src) {
        }
        src = (const Uint32 *)src + 1;
        dst = (Uint32 *)dst + 1;
    } while (--num != 0);
}

#if REGION > REGION_JAPAN
/* njMemCopy2 starts at the next four-byte boundary */
/* clang-format off */
#ifdef DREAMCAST
#ifdef NONMATCHING
#else
/* @asm open: no inspect rule reads the NOPs its .ALIGN pads with */
#pragma asm
        .ALIGN      4
#pragma endasm
#endif
#endif
/* clang-format on */

#endif
void njMemCopy2(void *dst, const void *src, Sint32 num)
{
    do {
        /* @hack redundant: the empty switch on the copied half steers it into
         * R0 rather than R3; without it, 2 of 7 words differ */
        switch (*(Sint16 *)dst = *(const Sint16 *)src) {
        }
        src = (const Sint16 *)src + 1;
        dst = (Sint16 *)dst + 1;
    } while (--num != 0);
}

#if REGION > REGION_JAPAN
/* njMemCopy starts at the next four-byte boundary */
/* clang-format off */
#ifdef DREAMCAST
#ifdef NONMATCHING
#else
/* @asm open: no inspect rule reads the NOPs its .ALIGN pads with */
#pragma asm
        .ALIGN      4
#pragma endasm
#endif
#endif
/* clang-format on */

#endif
void njMemCopy(void *dst, const void *src, Sint32 num)
{
#ifdef DREAMCAST
#ifdef NONMATCHING
    /* this side copies by memcpy, which runs SH4ZAM's copies. memcpy copies
     * blocks that overlap as memmove does, where the shipped loop copies
     * forward, and so repeats src's first bytes through a dst above src. no
     * caller passes such blocks. a num of 0 or less takes the shipped loop,
     * which runs on until the count wraps */
    if (num > 0) {
        memcpy(dst, src, (size_t)num);
        return;
    }
#endif
#endif
    do {
        /* @hack redundant: the empty switch on the copied byte steers it into
         * R0 rather than R3; without it, 2 of 7 words differ */
        switch (*(Sint8 *)dst = *(const Sint8 *)src) {
        }
        src = (const Sint8 *)src + 1;
        dst = (Sint8 *)dst + 1;
    } while (--num != 0);
}
