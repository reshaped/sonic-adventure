/* the Dreamcast's crash screen, as crash.h describes it. it draws 3 by 5
 * glyphs, each dot SCALE pixels square, into the frame buffer FB_R_SOF1 names.
 * it calls nothing of the renderer's and divides nothing, so an exception, an
 * interrupt or the vblank's handler can run it whatever the game was doing.
 *
 * the screen's lines, top to bottom. CRASH and the event's code, HANG and
 * the vblanks since the last frame, or port_stop's words and number. then a
 * line of its own where there is one to show: the event's cause as causes
 * names it, IN A HANDLER OVER and the PC under that handler where the vblank
 * stopped one, or port_stop's name. PC, the instruction that faulted, that
 * the event or the vblank stopped, or that port_stop returns to. PR, where
 * its function returns to, for a crash and for a hang whose frame the screen
 * finds. SR, the status register there. SP, the stopped code's stack
 * pointer or port_stop's, with what the event's code adds: ADDR, the address
 * a TLB exception's or an address error's access asked for, FPSCR for an FPU
 * exception, TRAPA's number, or BUS and the system bus's normal, external
 * and error status for an IRL interrupt. MODE and STAGE, the game's mode, and
 * its stage and act as stage_get_stage_act gives them. R0 to R14, four to a
 * line, for a crash and for a hang whose frame the screen finds. a crash and
 * port_stop then show VBLANK PC, the PC the latest vblank found, and a hang
 * SEEN, the latest PCs the vblanks found since the game last ran. last come
 * the callers: each word of the stopped code's stack that addresses the
 * instruction after a call's delay slot, behind its offset from SP, nearest
 * first. they are what the stack holds, not an unwinding: a word a returned
 * function left there shows too. make dc's symbols for the build that drew
 * the screen turn each address into a name */
#include "engine/dc/crash.h"

#include <machine.h>
#include <sg_chain.h>
#include <sg_xpt.h>
#include <sh4zam/shz_mem.h>
#include <shinobi.h>

#include "engine/dc/dreamcast.h"
#include "main.h"
#include "stage/stage.h"

/* the PowerVR's registers that say which buffer the screen reads and how
 * deep its pixels are, and where video memory lies for 32-bit access. video
 * memory takes no 8-bit write, so the screen is written a word at a time.
 * SH4ZAM's shz_memcpy4 copies a cell's rows there by MOV.L alone */
#define REG(address) (*(volatile Uint32 *)(address))
#define FB_R_CTRL REG(0xa05f8044)
#define FB_R_SOF1 REG(0xa05f8050)
#define FB_R_SOF2 REG(0xa05f8054)
#define FB_DEPTH_SHIFT 2
#define FB_DEPTH_MASK 3
#define VIDEO_MEMORY 0xa5000000
#define VIDEO_SIZE 0x00800000
#define VIDEO_OFFSET (VIDEO_SIZE - 4)
/* the CPU's registers for the event it last took: an exception's code and an
 * interrupt's, the address a TLB exception's or an address error's access
 * asked for, and TRAPA's number, TRA_SHIFT bits up */
#define EXPEVT_AT 0xff000024
#define INTEVT_AT 0xff000028
#define TEA REG(0xff00000c)
#define TRA REG(0xff000020)
#define TRA_SHIFT 2
/* the system bus's interrupt status, normal, external and error, whose
 * sources raise the CPU's IRL interrupts */
#define BUS_NORMAL REG(0xa05f6900)
#define BUS_EXTERNAL REG(0xa05f6904)
#define BUS_ERROR REG(0xa05f6908)
/* timer 2's registers and IPRA for the port's priority-15 stall watchdog,
 * which ticks once a second (50 MHz / 1024 = 48828 counts) and catches hangs
 * while SR.BL is clear and SR.IMASK is below 15 (including level 6..14 or a
 * wedged vblank handler). TMU0 is Shinobi's system timer and TMU1 is the
 * game's frame timer (src/system/timer.c); nothing in the game calls
 * syTmrGen* on TMU2. crash_stop disarms TMU2 in sbExitSystem */
#define TSTR (*(volatile Uint8 *)0xffd80004)
#define TCOR2 (*(volatile Uint32 *)0xffd80020)
#define TCNT2 (*(volatile Uint32 *)0xffd80024)
#define TCR2 (*(volatile Uint16 *)0xffd80028)
#define IPRA (*(volatile Uint16 *)0xffd00004)
#define STR2 0x04
#define UNF 0x0100
#define UNIE 0x0020
#define TICK_PRIORITY 0x00f0
#define TICK_COUNTS 48828
#define STALL_TICKS 10

/* SR's bits that block exceptions and interrupts, select the second
 * register bank and disable the FPU, and its interrupt mask */
#define SR_BL 0x10000000
#define SR_RB 0x20000000
#define SR_FD 0x00008000
#define SR_IMASK 0xf0
/* the FPSCR the game's C runs under, as Shinobi's masters give a handler:
 * single precision, rounding toward zero, and a denormal taken as 0 */
#define GAME_FPSCR 0x00040001

/* the events' codes, CODE_STEP apart below CODE_END, as EXPEVT gives an
 * exception's and INTEVT an interrupt's. a TLB exception's code or an
 * address error's lies from CODE_TLB_MISS_READ to CODE_ADDRESS_WRITE, and an
 * IRL interrupt's from CODE_IRL_FIRST to CODE_IRL_LAST */
#define CODE_TLB_MISS_READ 0x040
#define CODE_ADDRESS_WRITE 0x100
#define CODE_FPU 0x120
#define CODE_TRAPA 0x160
#define CODE_IRL_FIRST 0x200
#define CODE_IRL_LAST 0x3c0
#define CODE_STEP 0x20
#define CODE_END 0x840
/* the vectors the screen takes, as offsets from VBR: general exceptions, TLB
 * misses and interrupts */
#define GENERAL_VECTOR 0x100
#define TLB_MISS_VECTOR 0x400
#define INTERRUPT_VECTOR 0x600
/* where crash_install copies Shinobi's exception stub and its interrupt
 * stub, as offsets from VBR: past the trampolines at GENERAL_VECTOR and
 * INTERRUPT_VECTOR, clear of the handler words, and in RAM's first 64 KB, as
 * syIntInit's copies are. a stub stores R0 in a word of its own and loads it
 * back by a PC-relative MOV.L before it jumps to its master. a recompiler
 * that takes a word of a code page as a constant, as one may past RAM's
 * first 64 KB, would give that MOV.L the word from before the store, and the
 * master another R0 */
#define EXCEPTION_STUB 0x110
#define INTERRUPT_STUB 0x610
/* a code's handler, the word USER_VECT names and the masters call, lies
 * at VBR + HANDLERS + code / 8. the entry divides the code by three shifts */
#define HANDLERS 0x1c0

/* the picture is WIDTH pixels across. the text starts inside the title-safe
 * area, in cells of a glyph and a dot's gap */
#define WIDTH 640
#define LEFT 40
#define TOP 44
#define SCALE 3
#define GLYPH_W 3
#define GLYPH_H 5
#define CELL_W ((GLYPH_W + 1) * SCALE)
#define CELL_H ((GLYPH_H + 1) * SCALE)
#define COLUMNS 44
#define MAX_LINES 18
/* the most bytes a pixel takes */
#define PIXEL_BYTES 4
/* the first pixel past the last cell's bottom row, from the scanout base */
#define REPORT_END                                                             \
    ((TOP + MAX_LINES * CELL_H - 1) * WIDTH + LEFT + COLUMNS * CELL_W)

/* the vblanks with no frame and no picture that make a hang, half a minute
 * at 60 Hz, and the vblanks between its writes after that. a load takes
 * less than half a minute unless a read stalls or slows to a crawl. GDFS
 * times a read out after 20 seconds without a sector. stopping the read can
 * take 40 seconds more. the screen can then show over a load that recovers,
 * until the game's next picture */
#define CRASH_HANG 1800
#define HANG_AGAIN 30
/* the PCs a hang's SEEN shows */
#define SEEN_PCS 4

/* main memory: MEMORY_SIZE bytes from MEMORY, in each view. an address reads
 * it where its low VIEW_SHIFT bits fall there and it lies under
 * VIEWS_END, past which the CPU has no view of it. the game's code runs in
 * two of the views, CODE_VIEW and CODE_VIEW_LOW, and a module loads through
 * the lower one */
#define MEMORY 0x0c000000
#define MEMORY_SIZE 0x01000000
#define VIEW_SHIFT 29
#define VIEWS_END 0xc0000000
#define CODE_VIEW 0x8c
#define CODE_VIEW_LOW 0x0c
#define CODE_VIEW_SHIFT 24
/* the words of the stopped code's stack the screen reads, and the callers
 * it shows, three to a line */
#define STACK_WORDS 512
#define CALLERS_SHOWN 24
#define CALLERS_A_LINE 3
/* a call returns CALL_RETURN bytes past its instruction, after the delay
 * slot. the calls are JSR @Rn, BSRF Rn and BSR */
#define CALL_RETURN 4
#define IS_JSR(op) (((op) & 0xf0ff) == 0x400b)
#define IS_BSRF(op) (((op) & 0xf0ff) == 0x0003)
#define IS_BSR(op) (((op) & 0xf000) == 0xb000)

/* the frame syIntMasterISR_2 pushes for an event, by its words from its top
 * down: the stopped code's SR, PC and PR, then R14 down to R0, which lies
 * FRAME_R0 words below the top. the frame's R0 to R7 are the bank the
 * master runs in, the second, since taking the event sets SR.RB */
#define FRAME_SSR 1
#define FRAME_SPC 2
#define FRAME_PR 3
#define FRAME_R0 22

/* the words of the stack a report runs on */
#define OWN_STACK_WORDS 1024

/* each glyph's rows from the top, three bits a row, the left dot the high
 * bit */
#define G(a, b, c, d, e)                                                       \
    (Uint16)((a) << 12 | (b) << 9 | (c) << 6 | (d) << 3 | (e))
static const Uint16 digits[10] = {
    G(7, 5, 5, 5, 7), G(2, 6, 2, 2, 7), G(7, 1, 7, 4, 7), G(7, 1, 7, 1, 7),
    G(5, 5, 7, 1, 1), G(7, 4, 7, 1, 7), G(7, 4, 7, 5, 7), G(7, 1, 1, 1, 1),
    G(7, 5, 7, 5, 7), G(7, 5, 7, 1, 7),
};
static const Uint16 letters[26] = {
    G(7, 5, 7, 5, 5), G(6, 5, 6, 5, 6), G(7, 4, 4, 4, 7), G(6, 5, 5, 5, 6),
    G(7, 4, 7, 4, 7), G(7, 4, 7, 4, 4), G(7, 4, 5, 5, 7), G(5, 5, 7, 5, 5),
    G(7, 2, 2, 2, 7), G(1, 1, 1, 5, 7), G(5, 5, 6, 5, 5), G(4, 4, 4, 4, 7),
    G(5, 7, 7, 5, 5), G(7, 5, 5, 5, 5), G(7, 5, 5, 5, 7), G(7, 5, 7, 4, 4),
    G(7, 5, 5, 7, 1), G(7, 5, 6, 5, 5), G(7, 4, 7, 1, 7), G(7, 2, 2, 2, 2),
    G(5, 5, 5, 5, 7), G(5, 5, 5, 5, 2), G(5, 5, 7, 7, 5), G(5, 5, 2, 5, 5),
    G(5, 5, 2, 2, 2), G(7, 1, 2, 4, 7),
};
/* a hex digit past 9 is a small letter, so that no b or d reads as an 8 or
 * a 0 */
static const Uint16 small[6] = {
    G(0, 3, 5, 5, 3), G(4, 4, 6, 5, 6), G(0, 3, 4, 4, 3),
    G(1, 1, 3, 5, 3), G(2, 5, 7, 4, 3), G(3, 4, 6, 4, 4),
};
#define GLYPH_DOT G(0, 0, 0, 0, 2)
#define GLYPH_UNDERSCORE G(0, 0, 0, 0, 7)
#define GLYPH_HYPHEN G(0, 0, 7, 0, 0)

/* each event's cause by its code over CODE_STEP, or null for a code the CPU
 * gives no event. a TLB exception comes only where MMUCR turns the MMU on,
 * which nothing of the game's does. a TLB multiple hit resets the CPU and
 * never reaches a vector. an IRL interrupt's level is 15 less its code's
 * place from CODE_IRL_FIRST. the system bus raises levels 6, 4 and 2. the
 * other interrupts are the CPU's own units' */
static const char *const causes[CODE_END / CODE_STEP] = {
    [0x040 / CODE_STEP] = "TLB MISS ON A READ",
    [0x060 / CODE_STEP] = "TLB MISS ON A WRITE",
    [0x080 / CODE_STEP] = "INITIAL PAGE WRITE",
    [0x0a0 / CODE_STEP] = "TLB PROTECTION ON A READ",
    [0x0c0 / CODE_STEP] = "TLB PROTECTION ON A WRITE",
    [0x0e0 / CODE_STEP] = "ADDRESS ERROR ON A READ",
    [0x100 / CODE_STEP] = "ADDRESS ERROR ON A WRITE",
    [0x120 / CODE_STEP] = "FPU EXCEPTION",
    [0x140 / CODE_STEP] = "TLB MULTIPLE HIT",
    [0x160 / CODE_STEP] = "TRAPA",
    [0x180 / CODE_STEP] = "ILLEGAL INSTRUCTION",
    [0x1a0 / CODE_STEP] = "ILLEGAL INSTRUCTION IN A DELAY SLOT",
    [0x1c0 / CODE_STEP] = "NMI",
    [0x1e0 / CODE_STEP] = "USER BREAK",
    [0x200 / CODE_STEP] = "IRL INTERRUPT AT LEVEL 15",
    [0x220 / CODE_STEP] = "IRL INTERRUPT AT LEVEL 14",
    [0x240 / CODE_STEP] = "IRL INTERRUPT AT LEVEL 13",
    [0x260 / CODE_STEP] = "IRL INTERRUPT AT LEVEL 12",
    [0x280 / CODE_STEP] = "IRL INTERRUPT AT LEVEL 11",
    [0x2a0 / CODE_STEP] = "IRL INTERRUPT AT LEVEL 10",
    [0x2c0 / CODE_STEP] = "IRL INTERRUPT AT LEVEL 9",
    [0x2e0 / CODE_STEP] = "IRL INTERRUPT AT LEVEL 8",
    [0x300 / CODE_STEP] = "IRL INTERRUPT AT LEVEL 7",
    [0x320 / CODE_STEP] = "IRL INTERRUPT AT LEVEL 6",
    [0x340 / CODE_STEP] = "IRL INTERRUPT AT LEVEL 5",
    [0x360 / CODE_STEP] = "IRL INTERRUPT AT LEVEL 4",
    [0x380 / CODE_STEP] = "IRL INTERRUPT AT LEVEL 3",
    [0x3a0 / CODE_STEP] = "IRL INTERRUPT AT LEVEL 2",
    [0x3c0 / CODE_STEP] = "IRL INTERRUPT AT LEVEL 1",
    [0x400 / CODE_STEP] = "TMU0 UNDERFLOW",
    [0x420 / CODE_STEP] = "TMU1 UNDERFLOW",
    [0x440 / CODE_STEP] = "TMU2 UNDERFLOW",
    [0x460 / CODE_STEP] = "TMU2 INPUT CAPTURE",
    [0x480 / CODE_STEP] = "RTC ALARM",
    [0x4a0 / CODE_STEP] = "RTC PERIOD",
    [0x4c0 / CODE_STEP] = "RTC CARRY",
    [0x4e0 / CODE_STEP] = "SCI RECEIVE ERROR",
    [0x500 / CODE_STEP] = "SCI RECEIVE",
    [0x520 / CODE_STEP] = "SCI TRANSMIT",
    [0x540 / CODE_STEP] = "SCI TRANSMIT END",
    [0x560 / CODE_STEP] = "WATCHDOG INTERVAL",
    [0x580 / CODE_STEP] = "REFRESH COMPARE MATCH",
    [0x5a0 / CODE_STEP] = "REFRESH COUNTER OVERFLOW",
    [0x600 / CODE_STEP] = "H-UDI",
    [0x620 / CODE_STEP] = "GPIO",
    [0x640 / CODE_STEP] = "DMA END ON CHANNEL 0",
    [0x660 / CODE_STEP] = "DMA END ON CHANNEL 1",
    [0x680 / CODE_STEP] = "DMA END ON CHANNEL 2",
    [0x6a0 / CODE_STEP] = "DMA END ON CHANNEL 3",
    [0x6c0 / CODE_STEP] = "DMA ADDRESS ERROR",
    [0x700 / CODE_STEP] = "SCIF RECEIVE ERROR",
    [0x720 / CODE_STEP] = "SCIF RECEIVE",
    [0x740 / CODE_STEP] = "SCIF BREAK",
    [0x760 / CODE_STEP] = "SCIF TRANSMIT",
    [0x800 / CODE_STEP] = "FPU DISABLED",
    [0x820 / CODE_STEP] = "FPU DISABLED IN A DELAY SLOT",
};

/* the hang's handler runs after the vblank chain's others */
#define CHAIN_PRIORITY 0x7fffffff

/* what the entry keeps of the code an event stopped, before anything else
 * runs: PR, then R0 to R14. R0 to R7 are the bank's that SR.RB selected at
 * the entry, which the event set */
enum { SAVED_PR, SAVED_R0, SAVED_WORDS = SAVED_R0 + 15 };
static Uint32 saved[SAVED_WORDS];
/* what the entry keeps of each event while it decides, by its word in
 * kept: R1, the event's code, and the copy of Shinobi's stub where the event
 * goes on unless the screen takes it. then the copies of the exception stub
 * and the interrupt stub, which crash_install stores and the entries read,
 * and the FPSCR an event the screen takes found. the entry's assembly reads
 * the numbers */
#define KEPT_R1 0
#define KEPT_CODE 1
#define KEPT_STUB 2
#define KEPT_EXCEPTION_STUB 3
#define KEPT_INTERRUPT_STUB 4
#define KEPT_FPSCR 5
#define KEPT_WORDS 6
static Uint32 kept[KEPT_WORDS];
/* the reports begun: 0 until an event is taken. past 1, a report itself
 * faulted */
static Uint32 taken;
static Uint32 own_stack[OWN_STACK_WORDS];

/* where the game stopped. a crash's is the first event's, and nothing
 * writes it again */
static struct {
    Uint32 code;
    Uint32 pc;
    Uint32 sr;
    Uint32 sp;
    /* TRUE where pr holds the stopped code's PR, and where r holds its R0 to
     * R14 */
    int has_pr;
    int registers;
    Uint32 pr;
    Uint32 r[15];
    /* the SP line's word after SP and its details, or null for none */
    const char *label;
    int details;
    Uint32 detail[3];
} stopped;
/* the lines from the top down to the lowest any screen has drawn */
static int lines_drawn;

/* TRUE once crash_frame has joined the vblank's chain, and the frames it
 * has counted, the one word the game writes that the vblank's handler
 * reads */
static int started;
static volatile Uint32 frames;
/* the vblank's handler alone writes the rest: frames and _nj_vsync_count_
 * as the last vblank found them, the vblanks since either last moved, and
 * those until a hang next writes */
static Uint32 ended;
static Uint32 sent;
static Uint32 idle;
static Uint32 again;
/* vblanks counted by hang_vblank and watched once a second by timer 1's
 * priority-15 stall_tick handler */
static volatile Uint32 vblanks;
static Uint32 ticked;
static Uint32 stalled;
/* the PC the latest vblank found, or 0 before the first. seen holds the
 * latest seen_count of the PCs that differ, which the vblanks found since
 * the game last ran, the latest first */
static Uint32 vblank_last;
static Uint32 seen[SEEN_PCS];
static Uint32 seen_count;

static void report(void) __attribute__((noreturn, used));
static void report_again(void) __attribute__((noreturn, used));

/* the entries of the events the CPU takes at VBR. the CPU enters each with
 * SR.BL set, where a second exception would reset the console, and with
 * SR.RB set. so each runs on registers alone until it has a stack of its
 * own: the stopped code's R15 may be what failed.
 *
 * crash_exception_vector and crash_interrupt_vector are the trampolines
 * crash_install copies over Shinobi's stubs at VBR + GENERAL_VECTOR and
 * VBR + TLB_MISS_VECTOR, and at VBR + INTERRUPT_VECTOR. each keeps R0 in
 * DBR, which nothing of the game's or Shinobi's reads, since an event inside
 * a handler finds the handler's own R0 there, and jumps to its entry. the
 * CPU reads DBR only for a user break where BRCR.UBDE is set, and nothing
 * sets it.
 *
 * crash_exception_entry and crash_interrupt_entry keep R1, the code EXPEVT
 * or INTEVT gives, and the stub the event goes on to: the copy of
 * syIntExpISRTop or of syIntISRTop that crash_install made at
 * VBR + EXCEPTION_STUB or VBR + INTERRUPT_STUB. they read the code's
 * handler as Shinobi's masters do. where it is syIntBrkRteRte, which would
 * put the stopped code's registers back and jump to 0xac000010, they take
 * the event: they keep the registers in saved, move to own_stack, turn the
 * FPU on, keep FPSCR in kept and give it GAME_FPSCR, all under SR.BL, and
 * call report, or report_again where a report had begun. so neither runs
 * a C instruction under SR.FD or the stopped code's FPSCR, as an FPU
 * disabled exception or a fault in a run of paired moves leaves them. any
 * other handler's event goes on to the stub, with R1 back and R0 put back
 * in the jump's delay slot. DBR keeps the event's R0, and SR.T the test's
 * result: the stub reads neither, and the event kept T in SSR */
/* a macro's value as the assembler reads it */
#define TEXT(value) #value
#define AS(value) TEXT(value)
/* clang-format off */
__asm__("\t.pushsection\t.text.crash_entry,\"ax\",@progbits\n"
        "\t.align\t2\n"
        "\t.global\t_crash_exception_vector\n"
        "_crash_exception_vector:\n"
        "\tldc\tr0, dbr\n"
        "\tmov.l\t10f, r0\n"
        "\tjmp\t@r0\n"
        "\tnop\n"
        "\t.align\t2\n"
        "10:\t.long\t_crash_exception_entry\n"
        "\t.global\t_crash_exception_vector_end\n"
        "_crash_exception_vector_end:\n"
        "\t.global\t_crash_interrupt_vector\n"
        "_crash_interrupt_vector:\n"
        "\tldc\tr0, dbr\n"
        "\tmov.l\t11f, r0\n"
        "\tjmp\t@r0\n"
        "\tnop\n"
        "\t.align\t2\n"
        "11:\t.long\t_crash_interrupt_entry\n"
        "\t.global\t_crash_interrupt_vector_end\n"
        "_crash_interrupt_vector_end:\n"
        "_crash_exception_entry:\n"
        "\tmov.l\t20f, r0\n"
        "\tmov.l\tr1, @r0\n"
        "\tmov.l\t@(" AS(KEPT_EXCEPTION_STUB) "*4,r0), r1\n"
        "\tmov.l\tr1, @(" AS(KEPT_STUB) "*4,r0)\n"
        "\tmov.l\t22f, r1\n"
        "\tbra\t12f\n"
        "\tmov.l\t@r1, r1\n"
        "_crash_interrupt_entry:\n"
        "\tmov.l\t20f, r0\n"
        "\tmov.l\tr1, @r0\n"
        "\tmov.l\t@(" AS(KEPT_INTERRUPT_STUB) "*4,r0), r1\n"
        "\tmov.l\tr1, @(" AS(KEPT_STUB) "*4,r0)\n"
        "\tmov.l\t24f, r1\n"
        "\tmov.l\t@r1, r1\n"
        "12:\n"
        "\tmov.l\tr1, @(" AS(KEPT_CODE) "*4,r0)\n"
        "\tshlr2\tr1\n"
        "\tshlr\tr1\n"
        "\tstc\tvbr, r0\n"
        "\tadd\tr0, r1\n"
        "\tmov.w\t25f, r0\n"
        "\tmov.l\t@(r0,r1), r1\n"
        "\tmov.l\t26f, r0\n"
        "\tcmp/eq\tr0, r1\n"
        "\tmov.l\t20f, r0\n"
        "\tbt/s\t13f\n"
        "\tmov.l\t@r0, r1\n"
        "\tmov.l\t@(" AS(KEPT_STUB) "*4,r0), r0\n"
        "\tjmp\t@r0\n"
        "\tstc\tdbr, r0\n"
        "13:\n"
        "\tmov.l\t27f, r0\n"
        "\tmov.l\t@r0, r0\n"
        "\ttst\tr0, r0\n"
        "\tmov.l\t31f, r0\n"
        "\tbf\t14f\n"
        "\tmov.l\t28f, r0\n"
        "\tmov.l\tr14, @-r0\n"
        "\tmov.l\tr13, @-r0\n"
        "\tmov.l\tr12, @-r0\n"
        "\tmov.l\tr11, @-r0\n"
        "\tmov.l\tr10, @-r0\n"
        "\tmov.l\tr9, @-r0\n"
        "\tmov.l\tr8, @-r0\n"
        "\tmov.l\tr7, @-r0\n"
        "\tmov.l\tr6, @-r0\n"
        "\tmov.l\tr5, @-r0\n"
        "\tmov.l\tr4, @-r0\n"
        "\tmov.l\tr3, @-r0\n"
        "\tmov.l\tr2, @-r0\n"
        "\tmov.l\tr1, @-r0\n"
        "\tstc\tdbr, r1\n"
        "\tmov.l\tr1, @-r0\n"
        "\tsts\tpr, r1\n"
        "\tmov.l\tr1, @-r0\n"
        "\tmov.l\t30f, r0\n"
        "14:\n"
        "\tmov.l\t29f, r15\n"
        "\tstc\tsr, r1\n"
        "\tmov.l\t32f, r2\n"
        "\tand\tr2, r1\n"
        "\tldc\tr1, sr\n"
        "\tsts\tfpscr, r1\n"
        "\tmov.l\t20f, r2\n"
        "\tmov.l\tr1, @(" AS(KEPT_FPSCR) "*4,r2)\n"
        "\tmov.l\t33f, r1\n"
        "\tlds\tr1, fpscr\n"
        "\tjmp\t@r0\n"
        "\tnop\n"
        "\t.align\t1\n"
        "25:\t.word\t" AS(HANDLERS) "\n"
        "\t.align\t2\n"
        "20:\t.long\t%a0\n"
        "22:\t.long\t" AS(EXPEVT_AT) "\n"
        "24:\t.long\t" AS(INTEVT_AT) "\n"
        "26:\t.long\t_syIntBrkRteRte\n"
        "27:\t.long\t%a1\n"
        "28:\t.long\t%a2\n"
        "29:\t.long\t%a3\n"
        "30:\t.long\t%a4\n"
        "31:\t.long\t%a5\n"
        "32:\t.long\t~" AS(SR_FD) "\n"
        "33:\t.long\t" AS(GAME_FPSCR) "\n"
        "\t.popsection\n"
        :
        : "i"(kept), "i"(&taken), "i"(&saved[SAVED_WORDS]),
          "i"(&own_stack[OWN_STACK_WORDS]), "i"(report), "i"(report_again));
/* clang-format on */
/* the trampolines' words, each from its first to the word after its last */
extern const Uint32 crash_exception_vector[];
extern const Uint32 crash_exception_vector_end[];
extern const Uint32 crash_interrupt_vector[];
extern const Uint32 crash_interrupt_vector_end[];
/* Shinobi's two stubs, each from its first word to the word after its last:
 * the words syIntInit copies to VBR, but for the one at each stub's bottom */
extern Uint32 syIntExpISRTop[];
extern Uint32 syIntExpISRBottom[];
extern Uint32 syIntISRTop[];
extern Uint32 syIntISRBottom[];

static Uint32 glyph(char c)
{
    if (c >= '0' && c <= '9') {
        return digits[c - '0'];
    }
    if (c >= 'a' && c <= 'f') {
        return small[c - 'a'];
    }
    if (c >= 'A' && c <= 'Z') {
        return letters[c - 'A'];
    }
    switch (c) {
    case '.':
        return GLYPH_DOT;
    case '_':
        return GLYPH_UNDERSCORE;
    case '-':
        return GLYPH_HYPHEN;
    default:
        return 0;
    }
}

/* draw c in the cell at column and line, white on black, in the buffer the
 * screen shows. an interlaced picture keeps its two fields' lines by turns
 * in one buffer, so a line of the picture is a line of the buffer either
 * way. a cell's rows start on a word and end on one at each depth, since
 * LEFT, CELL_W and WIDTH are multiples of 4 pixels */
static void put(int column, int line, char c)
{
    Uint32 depth = (FB_R_CTRL >> FB_DEPTH_SHIFT) & FB_DEPTH_MASK;
    Uint32 bytes = depth == 3 ? 4 : depth == 2 ? 3 : 2;
    Uint32 first = FB_R_SOF1 & VIDEO_OFFSET;
    Uint32 second = FB_R_SOF2 & VIDEO_OFFSET;
    Uint32 words = (CELL_W * bytes) >> 2;
    Uint32 bits = glyph(c);
    /* a row of the cell as the buffer holds it. a lit pixel's bytes are all
     * 0xff at each depth, so their order within a word doesn't matter */
    Uint32 row[CELL_W * PIXEL_BYTES / sizeof(Uint32)];
    volatile Uint32 *to;
    Uint8 *byte;
    Uint32 i;
    int glyph_row;
    int dot;
    int y;

    if (second != 0 && second < first) {
        first = second;
    }
    if (first > VIDEO_SIZE - REPORT_END * bytes) {
        return;
    }
    to = (volatile Uint32 *)(VIDEO_MEMORY + first +
                             ((((TOP + (line * CELL_H)) * WIDTH) + LEFT +
                               (column * CELL_W)) *
                              bytes));
    for (glyph_row = 0; glyph_row <= GLYPH_H; glyph_row++) {
        byte = (Uint8 *)row;
        for (dot = 0; dot <= GLYPH_W; dot++) {
            int lit = glyph_row < GLYPH_H && dot < GLYPH_W &&
                      ((bits >> (((GLYPH_H - 1 - glyph_row) * GLYPH_W) +
                                 (GLYPH_W - 1 - dot))) &
                       1);

            for (i = 0; i < SCALE * bytes; i++) {
                *byte++ = lit ? 0xff : 0x00;
            }
        }
        for (y = 0; y < SCALE; y++) {
            shz_memcpy4((void *)to, row, words * 4);
            to += (WIDTH * bytes) >> 2;
        }
    }
}

static void draw(int line, const char *text)
{
    int column;

    if (line < 0 || line >= MAX_LINES) {
        return;
    }
    for (column = 0; column < COLUMNS; column++) {
        put(column, line, *text ? *text++ : ' ');
    }
    if (line >= lines_drawn) {
        lines_drawn = line + 1;
    }
}

/* blank the lines below line that an earlier screen drew. callers left there
 * would read as this screen's */
static void blank_below(int line)
{
    while (++line < lines_drawn) {
        draw(line, "");
    }
}

/* copy from to to in capitals, up to end, and return where it stopped */
static char *copy(char *to, const char *from, char *end)
{
    while (*from && to < end) {
        char c = *from++;

        *to++ = (char)(c >= 'a' && c <= 'z' ? c - 'a' + 'A' : c);
    }
    return to;
}

/* write value's low digits hex digits, the highest first */
static char *hex(char *to, Uint32 value, int digits, char *end)
{
    int shift;

    for (shift = (digits - 1) * 4; shift >= 0 && to < end; shift -= 4) {
        Uint32 digit = (value >> shift) & 15;

        *to++ = (char)(digit < 10 ? '0' + digit : 'a' + digit - 10);
    }
    return to;
}

/* write label, a space and value's eight digits, behind a space where the
 * line has text already */
static char *field(char *to, char *start, const char *label, Uint32 value,
                   char *end)
{
    if (to != start) {
        to = copy(to, " ", end);
    }
    to = copy(to, label, end);
    to = copy(to, " ", end);
    return hex(to, value, 8, end);
}

/* address's offset from the start of main memory in its view. below
 * VIEWS_END, an address outside main memory gives MEMORY_SIZE or more */
static Uint32 memory_offset(Uint32 address)
{
    return (address & ((1U << VIEW_SHIFT) - 1)) - MEMORY;
}

/* TRUE where address names bytes of main memory in a view the CPU reads,
 * aligned to bytes, a power of two */
static int in_memory(Uint32 address, Uint32 bytes)
{
    Uint32 offset = memory_offset(address);

    return address < VIEWS_END && (address & (bytes - 1)) == 0 &&
           offset < MEMORY_SIZE && bytes <= MEMORY_SIZE - offset;
}

/* TRUE where word could be a return address of the game's: the address, in
 * one of the views its code runs in, of the instruction after a call's
 * delay slot */
static int returns_from_call(Uint32 word)
{
    Uint32 view = word >> CODE_VIEW_SHIFT;
    Uint16 op;

    if ((view != CODE_VIEW && view != CODE_VIEW_LOW) ||
        !in_memory(word - CALL_RETURN, sizeof(Uint16))) {
        return FALSE;
    }
    op = *(const Uint16 *)(word - CALL_RETURN);
    return IS_JSR(op) || IS_BSRF(op) || IS_BSR(op);
}

/* code's cause, as causes names it, or null */
static const char *cause(Uint32 code)
{
    return code < CODE_END ? causes[code / CODE_STEP] : NULL;
}

/* write the first line, what and number, then name on a line of its own
 * where it isn't null. it returns the next line */
static int show_what(const char *what, Uint32 number, const char *name)
{
    char text[COLUMNS + 1];
    char *end = text + COLUMNS;
    char *to;
    int line = 0;

    to = copy(text, what, end);
    to = copy(to, " ", end);
    to = hex(to, number, 8, end);
    *to = 0;
    draw(line++, text);
    if (name != NULL) {
        to = copy(text, name, end);
        *to = 0;
        draw(line++, text);
    }
    return line;
}

/* write stopped's PC, PR where it has one, and SR, then its SP, label and
 * details, from line on */
static int show_where(int line)
{
    char text[COLUMNS + 1];
    char *end = text + COLUMNS;
    char *to;
    int i;

    to = field(text, text, "PC", stopped.pc, end);
    if (stopped.has_pr) {
        to = field(to, text, "PR", stopped.pr, end);
    }
    to = field(to, text, "SR", stopped.sr, end);
    *to = 0;
    draw(line++, text);
    to = field(text, text, "SP", stopped.sp, end);
    if (stopped.label != NULL) {
        to = field(to, text, stopped.label, stopped.detail[0], end);
        for (i = 1; i < stopped.details; i++) {
            to = copy(to, " ", end);
            to = hex(to, stopped.detail[i], 8, end);
        }
    }
    *to = 0;
    draw(line++, text);
    return line;
}

static int show_game(int line)
{
    char text[COLUMNS + 1];
    char *end = text + COLUMNS;
    char *to;

    to = field(text, text, "MODE", (Uint32)game_mode, end);
    to = field(to, text, "STAGE", (Uint32)stage_get_stage_act(), end);
    *to = 0;
    draw(line++, text);
    return line;
}

/* write stopped's R0 to R14, four to a line behind the first one's number,
 * where it holds them */
static int show_registers(int line)
{
    char text[COLUMNS + 1];
    char *end = text + COLUMNS;
    char *to = text;
    int i;

    if (!stopped.registers) {
        return line;
    }
    for (i = 0; i < 15; i++) {
        if ((i & 3) == 0) {
            to = copy(text, "R", end);
            to = hex(to, (Uint32)i, 1, end);
        }
        to = copy(to, " ", end);
        to = hex(to, stopped.r[i], 8, end);
        if ((i & 3) == 3 || i == 14) {
            *to = 0;
            draw(line++, text);
        }
    }
    return line;
}

/* write the PC the latest vblank found, where one has */
static int show_vblank(int line)
{
    char text[COLUMNS + 1];
    char *to;

    if (vblank_last == 0) {
        return line;
    }
    to = field(text, text, "VBLANK PC", vblank_last, text + COLUMNS);
    *to = 0;
    draw(line++, text);
    return line;
}

/* write the PCs seen holds, the latest first */
static int show_seen(int line)
{
    char text[COLUMNS + 1];
    char *end = text + COLUMNS;
    char *to = copy(text, "SEEN", end);
    Uint32 i;

    for (i = 0; i < seen_count; i++) {
        to = copy(to, " ", end);
        to = hex(to, seen[i], 8, end);
    }
    *to = 0;
    draw(line++, text);
    return line;
}

/* write the callers the stack at sp holds, as the header says, and blank the
 * lines below them. it reads the stack only where sp is a word's address in
 * main memory, and no further than memory's end in sp's view */
static void show_callers(int line, Uint32 sp)
{
    char text[COLUMNS + 1];
    char *end = text + COLUMNS;
    char *to = text;
    const Uint32 *stack = (const Uint32 *)sp;
    Uint32 words;
    Uint32 i;
    int shown = 0;
    int on_line = 0;

    if (!in_memory(sp, sizeof(Uint32))) {
        draw(line, "NO STACK AT SP");
        blank_below(line);
        return;
    }
    words = (MEMORY_SIZE - memory_offset(sp)) >> 2;
    if (words > STACK_WORDS) {
        words = STACK_WORDS;
    }
    for (i = 0; i < words && shown < CALLERS_SHOWN; i++) {
        Uint32 word = stack[i];

        if (!returns_from_call(word)) {
            continue;
        }
        to = hex(to, i * sizeof(Uint32), 3, end);
        to = copy(to, " ", end);
        to = hex(to, word, 8, end);
        to = copy(to, "  ", end);
        shown++;
        if (++on_line == CALLERS_A_LINE) {
            on_line = 0;
            *to = 0;
            draw(line++, text);
            to = text;
        }
    }
    *to = 0;
    draw(line, text);
    blank_below(line);
}

/* each STC and STS below is a volatile asm, so GCC drops none, merges it
 * with no other and keeps the volatile asms in their order. GCC can't see an
 * event or an LDC change the register it reads. it may still move its own
 * loads and stores across one */

/* clear SR.BL and mask every interrupt. an exception then enters the entry
 * again, where under SR.BL it would reset the console, and no interrupt's
 * handler runs. the LDC writes all of SR, T among it, and no load or store
 * moves across it, so the entry and report_again find taken and stopped as
 * the code before it left them */
static void unblock(void)
{
    Uint32 sr;

    __asm__ volatile("stc sr,%0" : "=r"(sr));
    sr = (sr & ~(Uint32)SR_BL) | SR_IMASK;
    __asm__ volatile("ldc %0,sr" : : "r"(sr) : "t", "memory");
}

/* set stopped's label and details by its code, as the header says. an FPU
 * exception's FPSCR is the one the entry kept */
static void read_detail(void)
{
    Uint32 code = stopped.code;

    stopped.label = NULL;
    stopped.details = 1;
    if (code >= CODE_TLB_MISS_READ && code <= CODE_ADDRESS_WRITE) {
        stopped.label = "ADDR";
        stopped.detail[0] = TEA;
    } else if (code == CODE_FPU) {
        stopped.label = "FPSCR";
        stopped.detail[0] = kept[KEPT_FPSCR];
    } else if (code == CODE_TRAPA) {
        stopped.label = "TRAPA";
        stopped.detail[0] = TRA >> TRA_SHIFT;
    } else if (code >= CODE_IRL_FIRST && code <= CODE_IRL_LAST) {
        stopped.label = "BUS";
        stopped.detail[0] = BUS_NORMAL;
        stopped.detail[1] = BUS_EXTERNAL;
        stopped.detail[2] = BUS_ERROR;
        stopped.details = 3;
    }
}

/* the entry's call for the first event it takes, on own_stack with SR.BL
 * set and the FPU on. it reads what the CPU kept of the stopped code into
 * stopped before anything else can fault: SPC, SSR and SGR hold its PC, SR
 * and R15 until the next exception. its R0 to R7 are the other bank's, or
 * saved's where it ran in this one, as a handler does. the game can't go
 * on, so it stays here */
static void report(void)
{
    Uint32 other[8];
    int i;

    __asm__ volatile("stc spc,%0" : "=r"(stopped.pc));
    __asm__ volatile("stc ssr,%0" : "=r"(stopped.sr));
    __asm__ volatile("stc sgr,%0" : "=r"(stopped.sp));
    __asm__ volatile("stc r0_bank,%0" : "=r"(other[0]));
    __asm__ volatile("stc r1_bank,%0" : "=r"(other[1]));
    __asm__ volatile("stc r2_bank,%0" : "=r"(other[2]));
    __asm__ volatile("stc r3_bank,%0" : "=r"(other[3]));
    __asm__ volatile("stc r4_bank,%0" : "=r"(other[4]));
    __asm__ volatile("stc r5_bank,%0" : "=r"(other[5]));
    __asm__ volatile("stc r6_bank,%0" : "=r"(other[6]));
    __asm__ volatile("stc r7_bank,%0" : "=r"(other[7]));
    stopped.code = kept[KEPT_CODE];
    read_detail();
    stopped.has_pr = TRUE;
    stopped.registers = TRUE;
    stopped.pr = saved[SAVED_PR];
    for (i = 0; i < 15; i++) {
        stopped.r[i] =
            i < 8 && !(stopped.sr & SR_RB) ? other[i] : saved[SAVED_R0 + i];
    }
    taken = 1;
    unblock();
    i = show_what("CRASH", stopped.code, cause(stopped.code));
    i = show_where(i);
    i = show_game(i);
    i = show_registers(i);
    i = show_vblank(i);
    show_callers(i, stopped.sp);
    for (;;) {
    }
}

/* the entry's call for an exception a report took: the report faulted. the
 * first event's record stands. the screen shows it again without the game's
 * state or the stack, which may be what faulted, and then the second
 * exception's code and PC. a third exception stops here unshown */
static void report_again(void)
{
    char text[COLUMNS + 1];
    char *end = text + COLUMNS;
    char *to;
    Uint32 pc;
    Uint32 code = kept[KEPT_CODE];
    int line;

    if (taken++ > 1) {
        for (;;) {
        }
    }
    __asm__ volatile("stc spc,%0" : "=r"(pc));
    unblock();
    line = show_what("CRASH", stopped.code, cause(stopped.code));
    line = show_where(line);
    to = field(text, text, "REPORT FAULTED", code, end);
    to = field(to, text, "PC", pc, end);
    *to = 0;
    draw(line, text);
    blank_below(line);
    for (;;) {
    }
}

/* copy the words from from to end to VBR + offset, and return that address.
 * SH4ZAM's shz_memcpy4 copies them by MOV.L, as the rows' copies are. each
 * stub and trampoline starts on 4 and ends after a word it holds, so it
 * spans whole words, and VBR + offset lies on 4, apart from them. the
 * operand cache holds the words until they are written back */
static Uint32 install(Uint32 offset, const Uint32 *from, const Uint32 *end)
{
    Uint32 *vector = (Uint32 *)((char *)get_vbr() + offset);
    Uint32 bytes = (Uint32)((const char *)end - (const char *)from);

    shz_memcpy4(vector, from, bytes);
    syCacheOCWB(vector, bytes);
    return (Uint32)vector;
}

void crash_install(void)
{
    int imask = get_imask();

    /* no interrupt comes while its vector is half written. the stubs' copies
     * come first, so that no trampoline sends an event on to one unwritten */
    set_imask(IMASK_ALL);
    kept[KEPT_EXCEPTION_STUB] =
        install(EXCEPTION_STUB, syIntExpISRTop, syIntExpISRBottom);
    kept[KEPT_INTERRUPT_STUB] =
        install(INTERRUPT_STUB, syIntISRTop, syIntISRBottom);
    install(GENERAL_VECTOR, crash_exception_vector, crash_exception_vector_end);
    install(TLB_MISS_VECTOR, crash_exception_vector,
            crash_exception_vector_end);
    install(INTERRUPT_VECTOR, crash_interrupt_vector,
            crash_interrupt_vector_end);
    /* the instruction cache may hold the stubs' */
    syCacheICI();
    set_imask(imask);
}

extern void *syIntIntStack;
extern void *syIntLastStack;
extern Sint32 syIntNestCount;
extern void syFbrSwitchToFiber_ISR_START(void);

/* the frame of the vblank's event where that event is the outermost one on
 * syIntIntStack, which syIntMasterISR_2 pushed at the stack's top before
 * any nested event could overwrite SPC and SSR, or null */
static const Uint32 *outer_frame(void)
{
    if (syIntIntStack == NULL || syIntNestCount != 1) {
        return NULL;
    }
    return (const Uint32 *)syIntIntStack;
}

/* the PC the vblank stopped, from the vblank's chain. a handler that asks
 * for a fiber switch writes syFbrSwitchToFiber_ISR_START over the outer
 * frame's PC. SPC then still holds the PC the vblank stopped: the chain runs
 * under mask 6, and no interrupt above it is unmasked at its source */
static Uint32 vblank_pc(const Uint32 *frame)
{
    Uint32 pc;

    if (frame != NULL &&
        frame[-FRAME_SPC] != (Uint32)syFbrSwitchToFiber_ISR_START) {
        return frame[-FRAME_SPC];
    }
    __asm__ volatile("stc spc,%0" : "=r"(pc));
    return pc;
}

/* move pc to seen's front: from its place in seen, or else from past the
 * PCs seen holds, which drops the oldest where seen is full */
static void note_seen(Uint32 pc)
{
    Uint32 i = 0;

    while (i < seen_count && seen[i] != pc) {
        i++;
    }
    if (i == SEEN_PCS) {
        i--;
    } else if (i == seen_count) {
        seen_count++;
    }
    for (; i > 0; i--) {
        seen[i] = seen[i - 1];
    }
    seen[0] = pc;
}

/* the game ran: no hang is under way */
static void ran(void)
{
    idle = 0;
    again = 0;
    seen_count = 0;
}

/* fill stopped with what the vblank stopped, and return the PC under the
 * handler the vblank stopped, or 0 where it stopped none.
 *
 * where the vblank is the outermost event, its frame lies at syIntIntStack's
 * top, and SP is syIntLastStack, which syIntMasterISR_2 kept. the vblank
 * stops a handler only where the handler has set its mask below 6, as the
 * level 4 chain's does. SPC, SSR and SGR then hold the handler's PC, SR and
 * stack pointer, the vblank's frame ends at that pointer, and the outer
 * frame holds the PC under the handlers. that frame is taken where its PC
 * is SPC. without a frame, stopped has no PR and no registers. R0 to R7 are
 * the frame's where the stopped code ran in the second bank, as a handler
 * does, and the first bank's otherwise, which no handler writes */
static Uint32 read_vblank(void)
{
    const Uint32 *frame = outer_frame();
    Uint32 bank[8];
    Uint32 spc;
    Uint32 under = 0;
    int i;

    __asm__ volatile("stc spc,%0" : "=r"(spc));
    __asm__ volatile("stc ssr,%0" : "=r"(stopped.sr));
    __asm__ volatile("stc sgr,%0" : "=r"(stopped.sp));
    __asm__ volatile("stc r0_bank,%0" : "=r"(bank[0]));
    __asm__ volatile("stc r1_bank,%0" : "=r"(bank[1]));
    __asm__ volatile("stc r2_bank,%0" : "=r"(bank[2]));
    __asm__ volatile("stc r3_bank,%0" : "=r"(bank[3]));
    __asm__ volatile("stc r4_bank,%0" : "=r"(bank[4]));
    __asm__ volatile("stc r5_bank,%0" : "=r"(bank[5]));
    __asm__ volatile("stc r6_bank,%0" : "=r"(bank[6]));
    __asm__ volatile("stc r7_bank,%0" : "=r"(bank[7]));
    stopped.code = 0;
    stopped.label = NULL;
    stopped.pc = spc;
    if (frame != NULL) {
        stopped.pc = vblank_pc(frame);
        if (frame[-FRAME_SPC] != (Uint32)syFbrSwitchToFiber_ISR_START) {
            stopped.sr = frame[-FRAME_SSR];
        }
        stopped.sp = (Uint32)syIntLastStack;
    } else if (syIntIntStack != NULL && syIntNestCount > 1) {
        under = ((const Uint32 *)syIntIntStack)[-FRAME_SPC];
        if (in_memory(stopped.sp - sizeof(Uint32), sizeof(Uint32)) &&
            memory_offset(stopped.sp) >= FRAME_R0 * sizeof(Uint32) &&
            ((const Uint32 *)stopped.sp)[-FRAME_SPC] == spc) {
            frame = (const Uint32 *)stopped.sp;
        }
    }
    stopped.has_pr = frame != NULL;
    stopped.registers = frame != NULL;
    if (frame != NULL) {
        stopped.pr = frame[-FRAME_PR];
        for (i = 0; i < 15; i++) {
            stopped.r[i] =
                i < 8 && !(stopped.sr & SR_RB) ? bank[i] : frame[i - FRAME_R0];
        }
    }
    return under;
}

/* the vblank chain's handler, which the vblank interrupt runs. it notes the
 * PC each vblank stopped, arms the TMU1 watchdog on its first observed
 * callback, and draws a hang's report */
static void start_ticks(void);

static void hang_vblank(void *arg)
{
    char text[COLUMNS + 1];
    char *to;
    Uint32 under;
    int imask;
    int line;

    (void)arg;
    vblanks++;
    if (vblanks == 1) {
        start_ticks();
    }
    vblank_last = vblank_pc(outer_frame());
    /* a frame's end is the game running, and so is a picture sent to be
     * shown. the count moves as the game asks a flip, ahead of the flip
     * itself. the movie player, and each other loop on njWaitVSync, ends no
     * frame, and the opening's movies play for longer than CRASH_HANG */
    if (ended != frames || sent != _nj_vsync_count_) {
        ended = frames;
        sent = _nj_vsync_count_;
        ran();
        return;
    }
    note_seen(vblank_last);
    if (++idle < CRASH_HANG) {
        return;
    }
    if (again != 0) {
        again--;
        return;
    }
    again = HANG_AGAIN;
    imask = get_imask();
    set_imask(IMASK_ALL);
    under = read_vblank();
    line = show_what("HANG", idle, NULL);
    if (under != 0) {
        to = field(text, text, "IN A HANDLER OVER", under, text + COLUMNS);
        *to = 0;
        draw(line++, text);
    }
    line = show_where(line);
    line = show_game(line);
    line = show_registers(line);
    line = show_seen(line);
    show_callers(line, stopped.sp);
    set_imask(imask);
}

/* priority-15 timer 1 interrupt: clears UNF after reading TCR1 per the SH-4
 * TMU specification, and reports STALL if hang_vblank has not run for
 * STALL_TICKS consecutive seconds */
static void stall_tick(void)
{
    char text[COLUMNS + 1];
    char *to;
    Uint32 under;
    int imask;
    int line;

    (void)TCR2;
    TCR2 &= ~UNF;
    if (vblanks != ticked) {
        ticked = vblanks;
        stalled = 0;
        return;
    }
    if (++stalled < STALL_TICKS) {
        return;
    }
    imask = get_imask();
    set_imask(IMASK_ALL);
    under = read_vblank();
    line = show_what("STALL", stalled, NULL);
    if (under != 0) {
        to = field(text, text, "IN A HANDLER OVER", under, text + COLUMNS);
        *to = 0;
        draw(line++, text);
    }
    line = show_where(line);
    line = show_game(line);
    line = show_registers(line);
    line = show_vblank(line);
    show_callers(line, stopped.sp);
    set_imask(imask);
}

/* arm timer 2 at priority 15 once hang_vblank has been observed running,
 * provided TMU2 is still stopped and its USER_VECT slot still holds
 * syIntBrkRteRte (defensive checks against external use) */
static void start_ticks(void)
{
    int imask;

    imask = get_imask();
    set_imask(IMASK_ALL);
    if (!(TSTR & STR2) &&
        USER_VECT(SYD_INT_EVENT_TUNI2) == (Uint32)syIntBrkRteRte) {
        ticked = vblanks;
        stalled = 0;
        USER_VECT(SYD_INT_EVENT_TUNI2) = (Uint32)stall_tick;
        /* read TCR2 before clearing UNF per the SH-4 TMU specification */
        (void)TCR2;
        TCR2 = SYD_TMR_CLOCK_P1024 | UNIE;
        TCOR2 = TICK_COUNTS - 1;
        TCNT2 = TICK_COUNTS - 1;
        IPRA |= TICK_PRIORITY;
        TSTR |= STR2;
    }
    set_imask(imask);
}

void crash_stop(void)
{
    int imask;

    imask = get_imask();
    set_imask(IMASK_ALL);
    if (USER_VECT(SYD_INT_EVENT_TUNI2) == (Uint32)stall_tick) {
        TSTR &= ~STR2;
        (void)TCR2;
        TCR2 = 0;
        IPRA &= ~TICK_PRIORITY;
        USER_VECT(SYD_INT_EVENT_TUNI2) = (Uint32)syIntBrkRteRte;
    }
    set_imask(imask);
}

void crash_frame(void)
{
    if (!started) {
        started = TRUE;
        syChainAddHandler(SYD_CHAIN_EVENT_IML6_VBLANK, hang_vblank,
                          CHAIN_PRIORITY, NULL);
    }
    frames++;
}

void port_stop(const char *what, const char *name, Uint32 number)
{
    Uint32 sr;
    int line;

    /* SR as the caller left it. then nothing of the game's runs again, a
     * handler least of all, so no hang's report writes stopped after this */
    __asm__ volatile("stc sr,%0" : "=r"(sr));
    set_imask(IMASK_ALL);
    stopped.sr = sr;
    stopped.pc = (Uint32)__builtin_return_address(0);
    stopped.sp = (Uint32)__builtin_frame_address(0);
    stopped.code = 0;
    stopped.has_pr = FALSE;
    stopped.registers = FALSE;
    stopped.label = NULL;
    line = show_what(what, number, name);
    line = show_where(line);
    line = show_game(line);
    line = show_vblank(line);
    show_callers(line, stopped.sp);
    for (;;) {
    }
}
