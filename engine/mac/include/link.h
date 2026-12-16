/* glibc's name for the host's own class of an ELF type */
#ifndef MAC_LINK_H
#define MAC_LINK_H
#include "elf.h"
#define ElfW(type) Elf64_##type
#endif
