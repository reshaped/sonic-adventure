/* what the loader and the game's image say to each other. on a Mac the game
 * is an ELF image, built as Linux's is but with Apple's calling convention,
 * since Mach-O keeps no 32-bit address. loader.c is the program the system
 * starts, and holds the image as a section. engine/tools/mac_imports.py
 * writes the image's header, which its entry names, and its imports */
#ifndef MAC_IMAGE_H
#define MAC_IMAGE_H
#include <stddef.h>
#include <stdint.h>

/* a name the image takes from the program or its libraries. where bytes is 0
 * at takes the name's address, else the bytes the name holds */
struct mac_import {
    const char *name;
    void *at;
    uint64_t bytes;
};

struct mac_image {
    const struct mac_import *imports;
    uint64_t import_count;
    /* the image's constructors, which run once its imports are in place: the
     * game's C puts addresses in its tables by them */
    void (*const *constructors)(void);
    void (*const *constructors_end)(void);
    int (*start)(int argc, char **argv);
    /* symbols.c's: the image's own file, as the loader holds it */
    const uint8_t **file;
    size_t *file_bytes;
};
#endif
