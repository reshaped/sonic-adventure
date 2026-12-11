/* the Network SDK's utilities: two numbers, each with its own mark, kept in a
 * record below the program, which survives a jump to another program and
 * back */
#include <sg_xpt.h>

/* the record below the program: two numbers, then the magic of each. a
 * number counts only while its magic is set */
#define UTL_JUMP_NUMBER (*(Sint16 *)0x8c008200)
#define UTL_FLAG (*(Sint16 *)0x8c008202)
#define UTL_JUMP_MAGIC (*(Uint32 *)0x8c008204)
#define UTL_FLAG_MAGIC (*(Uint32 *)0x8c008208)
/* the bytes "AGES", read as a little-endian word */
#define UTL_MAGIC 0x53454741

/* the library's version banner */
#define TEXT_1_LENGTH 43
#include "network/ntutl/text.inc"

static const char *const utl_build = TEXT_1;

void ntUtlSetFlag(Sint16 flag);
Sint16 ntUtlGetFlag(void);
void ntUtlSetJumpNumber(Sint16 number);
Sint16 ntUtlGetJumpNumber(void);

void ntUtlSetFlag(Sint16 flag)
{
    UTL_FLAG = flag;
    UTL_FLAG_MAGIC = UTL_MAGIC;
}

Sint16 ntUtlGetFlag(void)
{
    if (UTL_FLAG_MAGIC != UTL_MAGIC) {
        return 0;
    }
    return UTL_FLAG;
}

void ntUtlSetJumpNumber(Sint16 number)
{
    UTL_JUMP_NUMBER = number;
    UTL_JUMP_MAGIC = UTL_MAGIC;
}

Sint16 ntUtlGetJumpNumber(void)
{
    if (UTL_JUMP_MAGIC != UTL_MAGIC) {
        return 0;
    }
    return UTL_JUMP_NUMBER;
}
