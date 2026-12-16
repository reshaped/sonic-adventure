/* the Mac's play. it holds the game's ELF image in its section __IMAGE,__elf
 * (image.h), maps it into the game's 4 GB of addresses at NATIVE_DOMAIN,
 * gives it the names it takes, and calls its main.
 *
 * the domain lies far above where macOS places a program, its libraries and
 * its heaps. the loader reserves it whole before a library can map more. the
 * runner then maps its areas over the reservation */
#include <dlfcn.h>
#include <elf.h>
#include <errno.h>
#include <libkern/OSCacheControl.h>
#include <mach-o/dyld.h>
#include <mach-o/getsect.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

#include "image.h"

extern const struct mach_header_64 _mh_execute_header;

#define DOMAIN_BYTES 0x100000000ULL

static void stop(const char *what, const char *why)
{
    fprintf(stderr, "sa1: can't %s: %s\n", what, why);
    exit(2);
}

static void reserve_domain(void)
{
    void *at = (void *)NATIVE_DOMAIN;

    if (mmap(at, DOMAIN_BYTES, PROT_NONE,
             MAP_PRIVATE | MAP_ANON | MAP_NORESERVE, -1, 0) != at) {
        stop("reserve the game's addresses", "something lies there");
    }
}

/* each segment's bytes at its address, under its own access */
static const struct mac_image *map_image(const uint8_t *file, size_t bytes)
{
    const Elf64_Ehdr *elf = (const Elf64_Ehdr *)file;
    const Elf64_Phdr *segments;
    uintptr_t page = (uintptr_t)getpagesize();

    if (bytes < sizeof *elf || memcmp(elf->e_ident, "\177ELF", 4) != 0) {
        stop("read the game's image", "it is no ELF file");
    }
    segments = (const Elf64_Phdr *)(file + elf->e_phoff);
    for (int i = 0; i < elf->e_phnum; i++) {
        const Elf64_Phdr *s = &segments[i];
        uintptr_t from = s->p_vaddr & ~(page - 1);
        uintptr_t to = (s->p_vaddr + s->p_memsz + page - 1) & ~(page - 1);
        int access = PROT_READ | (s->p_flags & PF_X   ? PROT_EXEC
                                  : s->p_flags & PF_W ? PROT_WRITE
                                                      : 0);

        if (s->p_type != PT_LOAD || !s->p_memsz) {
            continue;
        }
        if (from < NATIVE_DOMAIN || to > NATIVE_DOMAIN + DOMAIN_BYTES ||
            mmap((void *)from, to - from, PROT_READ | PROT_WRITE,
                 MAP_PRIVATE | MAP_ANON | MAP_FIXED, -1, 0) != (void *)from) {
            stop("map the game's image", strerror(errno));
        }
        memcpy((void *)(uintptr_t)s->p_vaddr, file + s->p_offset, s->p_filesz);
        if (s->p_flags & PF_X) {
            sys_icache_invalidate((void *)from, to - from);
        }
        if (mprotect((void *)from, to - from, access) != 0) {
            stop("protect the game's image", strerror(errno));
        }
    }
    return (const struct mac_image *)(uintptr_t)elf->e_entry;
}

static void give_imports(const struct mac_image *image)
{
    int lacking = 0;

    for (uint64_t i = 0; i < image->import_count; i++) {
        const struct mac_import *import = &image->imports[i];
        void *found = dlsym(RTLD_DEFAULT, import->name);

        if (!found) {
            fprintf(stderr, "sa1: no %s in this program or its libraries\n",
                    import->name);
            lacking++;
        } else if (import->bytes) {
            memcpy(import->at, found, import->bytes);
        } else {
            *(void **)import->at = found;
        }
    }
    if (lacking) {
        stop("start the game", "it lacks the names above");
    }
}

int main(int argc, char **argv)
{
    unsigned long bytes = 0;
    const uint8_t *file;
    const struct mac_image *image;

    reserve_domain();
    file = getsectiondata(&_mh_execute_header, "__IMAGE", "__elf", &bytes);
    if (!file) {
        stop("read the game's image", "this program holds none");
    }
    image = map_image(file, bytes);
    give_imports(image);
    *image->file = file;
    *image->file_bytes = bytes;
    for (void (*const *made)(void) = image->constructors;
         made != image->constructors_end; made++) {
        (*made)();
    }
    return image->start(argc, argv);
}
