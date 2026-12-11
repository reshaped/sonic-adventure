/* the Mystic Ruins garden: the stage's task */
#ifndef AL_GARDEN02_GARDEN_H
#define AL_GARDEN02_GARDEN_H

#include "event/script.h"
#if REGION > REGION_JAPAN
#include "system/language.h"
#endif
#include "system/task.h"

#if REGION <= REGION_JAPAN
/* the table 1ST_READ.BIN's stage_scripts names for STAGE_ALIFE_MR. the garden's
 * generated data holds it in section D, so it isn't const */
extern struct script_row mystic_ruins_garden_script_table[];
#else
/* the tables 1ST_READ.BIN's stage_scripts names for STAGE_ALIFE_MR, one for
 * each text language. the garden's generated data holds them in section D,
 * so they aren't const */
extern struct script_row mystic_ruins_garden_script_table[TEXT_LANGUAGES][2];
#endif

/* the stage task's step, which 1ST_READ.BIN's stage_steps names for
 * STAGE_ALIFE_MR */
void mystic_ruins_garden_step(struct task *task);

#endif
