#include <string.h>
#ifdef DREAMCAST
#ifdef NONMATCHING
#include <zam.h>
#include <sh4zam/shz_mem.h>
#include <stdint.h>

/* the shipped memcpy below defines memmove, since it copies blocks that
 * overlap as memmove must. this side's own memcpy comes after it */
#define memcpy memmove
#endif
#endif

#if REGION <= REGION_JAPAN
/* it copies backward when s1 is above s2, so blocks that overlap copy as
 * memmove copies them */
void *memcpy(void *s1, const void *s2, size_t n)
{
    size_t i;
    unsigned char *to;
    const unsigned char *from;

    if (s1 != s2) {
        if (s1 < s2) {
            to = s1;
            from = s2;
            for (i = 0; i < n; ++i) {
                *to++ = *from++;
            }
        } else {
            to = (unsigned char *)s1 + n;
            from = (const unsigned char *)s2 + n;
            for (i = 0; i < n; ++i) {
                *--to = *--from;
            }
        }
    }
    return s1;
}
#else
/* it copies by long words where s1, s2 and n are all multiples of 4. where
 * all three are even, it copies by words, and otherwise by bytes. it copies
 * backward when s1 is above s2, so blocks that overlap copy as memmove copies
 * them */
void *memcpy(void *s1, const void *s2, size_t n)
{
    unsigned long low;
    size_t words;
    size_t longs;

    if (s1 != s2 && n > 0) {
        low = (unsigned long)s1 | (unsigned long)s2 | n;
        longs = n >> 2;
        /* @bug arithmetic: a block copied by words counts them from the low
         * 16 bits of n (EXTU.W at 0x8c10d26e), so a block of 64 KB or more
         * whose ends lie on 2 but not 4 copies n mod 64 KB bytes, and none
         * when that is 0 (DT at 0x8c10d2f8 then runs from 0) */
#ifdef NONMATCHING
        /* repairs the count the tag names */
        words = n >> 1;
#else
        words = (unsigned short)n >> 1;
#endif
        if (s1 < s2) {
            if ((low & 1) == 0) {
                if ((low & 3) == 0) {
                    long *to = s1;
                    const long *from = s2;

                    n = longs;
                    do {
                        *to++ = *from++;
                    } while (--n != 0);
                } else {
                    short *to = s1;
                    const short *from = s2;

                    n = words;
                    do {
                        *to++ = *from++;
                    } while (--n != 0);
                }
            } else {
                char *to = s1;
                const char *from = s2;

                do {
                    *to++ = *from++;
                } while (--n != 0);
            }
        } else {
            if ((low & 1) == 0) {
                if ((low & 3) == 0) {
                    long *to = (long *)((char *)s1 + n);
                    const long *from = (const long *)((const char *)s2 + n);

                    n = longs;
                    do {
                        *--to = *--from;
                    } while (--n != 0);
                } else {
                    short *to = (short *)((char *)s1 + n);
                    const short *from = (const short *)((const char *)s2 + n);

                    n = words;
                    do {
                        *--to = *--from;
                    } while (--n != 0);
                }
            } else {
                char *to = (char *)s1 + n;
                const char *from = (const char *)s2 + n;

                do {
                    *--to = *--from;
                } while (--n != 0);
            }
        }
    }
    return s1;
}
#endif

#ifdef DREAMCAST
#ifdef NONMATCHING
#undef memcpy

/* the fewest bytes memcpy hands shz_memcpy, which picks among SH4ZAM's
 * copies as it runs. it copies up to 31 bytes one at a time to reach a line,
 * then claims each line it fills by MOVCA.L, where a store that misses would
 * read the line from memory first. a shorter block takes the copy of one
 * width that its alignment allows, as shz_memcpy's page advises where the
 * caller knows the alignment. only a console can show where it pays best */
#define LARGE 256

/* SH4ZAM's copy of a large block, and its copy of halfwords. each lies out
 * of line, so that memcpy saves no register for a block it copies itself */
static __attribute__((noinline)) void *copy_large(void *s1, const void *s2,
                                                  size_t n)
{
    return shz_memcpy(s1, s2, n);
}

static __attribute__((noinline)) void *copy_halves(void *s1, const void *s2,
                                                   size_t n)
{
    return shz_memcpy2(s1, s2, n);
}

/* memmove, the shipped memcpy, copies a block that overlaps, and one outside
 * system RAM, by the bytes the shipped memcpy stores. shz_memcpy copies a
 * block of LARGE bytes or more whose source lies on 4: it fills whole lines
 * by pairs of floats, claiming each by MOVCA.L, and calls _shz_memcpy128_sh4_
 * for four lines at a time. that routine pushes the floats and the XMTRX it
 * keeps through R15, so an interrupt's frame lands below them, and takes up
 * to 95 bytes of stack. for such a block, shz_memcpy calls memcpy only with a
 * source off 4, which takes a copy of a single width here, so memcpy runs at
 * most twice. the rest copy 4, 2 or 1 bytes at a time, as the alignment of
 * the three allows */
void *memcpy(void *s1, const void *s2, size_t n)
{
    uintptr_t to = (uintptr_t)s1;
    uintptr_t from = (uintptr_t)s2;
    uintptr_t low = to | from | n;

    if (!zam_in_system_ram(to) || !zam_in_system_ram(from) ||
        (to < from + n && from < to + n)) {
        return memmove(s1, s2, n);
    }
    if (n >= LARGE && from % 4 == 0) {
        return copy_large(s1, s2, n);
    }
    if (low % 4 == 0) {
        return shz_memcpy4(s1, s2, n);
    }
    if (low % 2 == 0) {
        return copy_halves(s1, s2, n);
    }
    return shz_memcpy1(s1, s2, n);
}
#endif
#endif
