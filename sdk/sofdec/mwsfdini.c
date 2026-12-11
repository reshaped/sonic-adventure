/* Sofdec's setup before syHwInit, which moves exceptions and interrupts to a
 * stack of their own */
#include <sg_xpt.h>
#if REGION <= REGION_JAPAN
#include <shinobi.h>
#endif
#include <sofdec.h>

#if REGION <= REGION_JAPAN
/* Shinobi's interrupt mode and stack, which syHwInit passes to syIntInit.
 * syhw.c defines sygIntMode const, which puts it in the constant section. this
 * declaration drops the const, and mwPlyPreInitSofdec writes it there: the
 * section is in RAM, so the store takes effect */
extern Uint32 sygIntMode;
extern void *sygIntStack;
#else
/* sg_syfb.c defines it, and no header declares it. it sets Shinobi's
 * interrupt mode and stack, which syHwInit passes to syIntInit, and the
 * fibers' interrupt stack */
Sint32 syFbrPreInit(Sint32 *stack, int nword);
#endif

Uint32 mwsfdg_intStack[MWSFD_INT_STACK_WORDS];

#if REGION <= REGION_JAPAN
void mwPlyPreInitSofdec(void)
{
    sygIntMode = SYD_INT_MODE_INTSTACK;
    sygIntStack = mwsfdg_intStack + MWSFD_INT_STACK_WORDS;
}
#else
/* US 1.005 hands the stack to syFbrPreInit, where Japan's set the mode and
 * the stack's end itself */
void mwPlyPreInitSofdec(void)
{
    syFbrPreInit((Sint32 *)mwsfdg_intStack, MWSFD_INT_STACK_WORDS);
}
#endif
