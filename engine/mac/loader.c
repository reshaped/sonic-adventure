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
#include <mach-o/loader.h>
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

/* each segment's bytes at its address, under its own access. the image is
 * this program's own, but the loader reads no word of it past its end, maps
 * no two segments on one page, and maps none outside the domain */
static const struct mac_image *map_image(const uint8_t *file, size_t bytes)
{
    const Elf64_Ehdr *elf = (const Elf64_Ehdr *)file;
    const Elf64_Phdr *segments;
    uintptr_t page = (uintptr_t)getpagesize();
    uintptr_t mapped = NATIVE_DOMAIN;

    if (bytes < sizeof *elf || memcmp(elf->e_ident, "\177ELF", 4) != 0 ||
        elf->e_ident[EI_CLASS] != ELFCLASS64) {
        stop("read the game's image", "it is no 64-bit ELF file");
    }
    if (elf->e_phentsize != sizeof *segments || elf->e_phoff > bytes ||
        elf->e_phnum > (bytes - elf->e_phoff) / sizeof *segments) {
        stop("read the game's image", "its segments lie past its end");
    }
    segments = (const Elf64_Phdr *)(file + elf->e_phoff);
    for (int i = 0; i < elf->e_phnum; i++) {
        const Elf64_Phdr *s = &segments[i];
        uintptr_t from = s->p_vaddr & ~(page - 1);
        uintptr_t to = (s->p_vaddr + s->p_memsz + page - 1) & ~(page - 1);
        int access = PROT_READ | (s->p_flags & PF_X ? PROT_EXEC : 0) |
                     (s->p_flags & PF_W ? PROT_WRITE : 0);

        if (s->p_type != PT_LOAD || !s->p_memsz) {
            continue;
        }
        if (s->p_offset > bytes || s->p_filesz > bytes - s->p_offset ||
            s->p_filesz > s->p_memsz) {
            stop("read the game's image", "a segment lies past its end");
        }
        /* a page takes one access, and macOS gives none both */
        if ((access & (PROT_WRITE | PROT_EXEC)) == (PROT_WRITE | PROT_EXEC)) {
            stop("map the game's image",
                 "a segment is both writable and executable");
        }
        /* the link lays the segments out in order, each on pages of its own
         * (-z common-page-size), so one that starts below the last one's end
         * would map over it */
        if (s->p_vaddr < NATIVE_DOMAIN || s->p_memsz > DOMAIN_BYTES ||
            s->p_vaddr - NATIVE_DOMAIN > DOMAIN_BYTES - s->p_memsz) {
            stop("map the game's image", "a segment lies outside the domain");
        }
        if (from < mapped) {
            stop("map the game's image", "a segment lies on another's pages");
        }
        if (mmap((void *)from, to - from, PROT_READ | PROT_WRITE,
                 MAP_PRIVATE | MAP_ANON | MAP_FIXED, -1, 0) != (void *)from) {
            stop("map the game's image", strerror(errno));
        }
        mapped = to;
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

/* the segment of a library's image that holds at, or null. a library of the
 * shared cache lies slid from where its own segments say, by the distance
 * of its header from its __TEXT's address */
static const struct segment_command_64 *segment_at(uintptr_t at)
{
    Dl_info info;
    const struct mach_header_64 *header;
    const struct load_command *command;
    uintptr_t slide = 0;
    int pass;

    if (!dladdr((void *)at, &info) || !info.dli_fbase) {
        return NULL;
    }
    header = info.dli_fbase;
    /* the first pass finds the slide, and the second the segment */
    for (pass = 0; pass < 2; pass++) {
        command = (const struct load_command *)(header + 1);
        for (uint32_t i = 0; i < header->ncmds; i++) {
            const struct segment_command_64 *segment =
                (const struct segment_command_64 *)command;

            if (command->cmd == LC_SEGMENT_64) {
                if (pass == 0 && strcmp(segment->segname, "__TEXT") == 0) {
                    slide = (uintptr_t)header - (uintptr_t)segment->vmaddr;
                } else if (pass == 1 &&
                           at - slide - segment->vmaddr < segment->vmsize) {
                    return segment;
                }
            }
            command = (const struct load_command *)((const char *)command +
                                                    command->cmdsize);
        }
    }
    return NULL;
}

/* whether at lies in code: a function's import jumps to it, which data the
 * library gives would not be */
static int is_code(void *at)
{
    const struct segment_command_64 *segment = segment_at((uintptr_t)at);

    return segment && (segment->initprot & VM_PROT_EXECUTE);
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
        } else if (!is_code(found)) {
            fprintf(stderr,
                    "sa1: %s is no function, so mac_imports.py's DATA "
                    "should name it\n",
                    import->name);
            lacking++;
        } else {
            *(void **)import->at = found;
        }
    }
    if (lacking) {
        stop("start the game", "it lacks the names above, or takes them "
                               "as what they are not");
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
