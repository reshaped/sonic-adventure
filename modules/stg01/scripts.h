/* the stage's hint rows */
#ifndef STG01_SCRIPTS_H
#define STG01_SCRIPTS_H

#include "event/script.h"
#if REGION > REGION_JAPAN
#include "system/language.h"
#endif

#define BEACH_SCRIPT_ROWS 12

#if REGION <= REGION_JAPAN
/* the table 1ST_READ.BIN's stage_scripts names for the stage */
extern const struct script_row beach_script_table[BEACH_SCRIPT_ROWS];
#else
/* the tables, one per text language, that 1ST_READ.BIN's stage_scripts
 * names for the stage */
extern const struct script_row beach_script_table[TEXT_LANGUAGES]
                                                 [BEACH_SCRIPT_ROWS];
#endif

#endif
