/* the debug menu titled <SELECT PROGRAM>: while X is held, pick a
 * program and run it in the menu's place */
#include <ninja.h>
#if REGION <= REGION_JAPAN
#include <sg_xpt.h>
#endif
#include <shinobi.h>

#include "debug/editor.h"
#include "debug/fog_editor.h"
#include "debug/seq_editor.h"
#include "hud/menu.h"
#include "stage/stage.h"
#include "system/pad.h"

/* program_select_step's modes. 1 is skipped: nothing sets program_mode to
 * it */
enum program_mode {
    PROGRAM_SELECT = 0, /* the menu shows while X is held */
    PROGRAM_RUN = 2 /* the chosen program steps */
};

/* a program on the debug menu. init readies it once, and exec steps it
 * until it returns -1. a NULL init ends the table */
struct program {
    char name[16];
    void (*init)(void);
    int (*exec)(void);
};

static void program_select_draw(void);

static struct program program_table[] = {
    {"SEQ EDITOR", seq_editor_init, seq_editor_exec},
    {"DUMMY", NULL, NULL},
};

static enum program_mode program_mode;
static int program_count;
static int program_cursor;
static int program_selected;

void program_select_init(void)
{
    struct program *program = program_table;

    program_count = 0;
    for (; program->init != NULL; program_count++, program++) {
        program->init();
    }
    light_editor_init();
    fog_editor_init();
    program_cursor = 0;
    program_mode = PROGRAM_SELECT;
}

void program_select_step(void)
{
    struct program *program;
    int result;

    switch (program_mode) {
    case PROGRAM_SELECT:
        if (per_info[0]->on & PDD_DGT_TX) {
            if (per_info[0]->press & PDD_DGT_KU) {
                program_cursor--;
            } else if (per_info[0]->press & PDD_DGT_KD) {
                program_cursor++;
            }
            if (program_cursor < 0) {
                program_cursor = program_count - 1;
            } else if (program_cursor >= program_count) {
                program_cursor = 0;
            }
            if (per_info[0]->press & PDD_DGT_ST) {
                program_selected = program_cursor;
                program_mode = PROGRAM_RUN;
            } else {
                program_select_draw();
                pause_disable();
            }
        } else {
            pause_enable();
        }
        break;
    case PROGRAM_RUN:
        program = &program_table[program_selected];
        result = program->exec();
        if (result == -1) {
            program_mode = PROGRAM_SELECT;
        }
        break;
    }
}

static void program_select_draw(void)
{
    int i;

    njPrintColor(0xff00ff00);
    njPrintC(NJM_LOCATION(10, 6), "<SELECT PROGRAM>");
    njPrintColor(0xffc0c0c0);
    for (i = 0; i < program_count; i++) {
        njPrintC(NJM_LOCATION(10, i + 8), program_table[i].name);
    }
    njPrintColor(0xffff0000);
    njPrintC(NJM_LOCATION(9, program_cursor + 8), ">");
    njPrintColor(0xffffffff);
}
