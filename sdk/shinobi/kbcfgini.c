/* kbCfgIni as the library calls it in Shinobi 1.41: the boot ROM's service,
 * then the two bytes of the flash's system record at FLASH_AREA copied into
 * the console's settings in low memory, where the flash holds them */
#include <sg_xpt.h>
#include <shinobi.h>

/* the flash's two bytes, and where the settings in low memory keep them */
#define FLASH_AREA 0x1a05e
#define AREA_BYTES 2
#define CFG_AREA ((Uint8 *)0x8c000070)
/* a byte of the flash that was never written */
#define FLASH_BLANK 0xff

/* the boot ROM's service itself (kcfg.src) */
Sint32 kbCfgIniRom(Sint32 which);

Sint32 kbCfgIni(Sint32 which)
{
    Sint32 result;
    Uint8 area[AREA_BYTES];
    Uint8 *cfg;

    result = kbCfgIniRom(which);
    if (syBtFlRead(FLASH_AREA, area, AREA_BYTES) == 0) {
        if (*area != FLASH_BLANK || area[1] != FLASH_BLANK) {
            cfg = CFG_AREA;
            *cfg++ = *area;
            *cfg = area[1];
            syCacheOCWB(CFG_AREA, AREA_BYTES);
        }
    }
    return result;
}
