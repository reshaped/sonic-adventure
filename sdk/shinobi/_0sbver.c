/* Shinobi version banner, which strt2.c references so that it links */

#if REGION <= REGION_JAPAN
const char __0ShinobiVersion[] =
    "\n"
    "--------------------------------------------------\n"
    " Shinobi Library for Dreamcast Version 1.25\n"
    " Copyright (C) 1998 SEGA\n"
    "--------------------------------------------------\n"
    "Shinobi Ver 1.25 Build:Nov 05 1998 19:20:11\n";
#else
const char __0ShinobiVersion[222] = {
#include "shinobi/_0sbver/__0ShinobiVersion.inc"
};
#endif
