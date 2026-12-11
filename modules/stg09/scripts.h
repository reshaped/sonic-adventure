/* the stage's hint rows */
#ifndef STG09_SCRIPTS_H
#define STG09_SCRIPTS_H

#include "event/script.h"
#if REGION > REGION_JAPAN
#include "system/language.h"
#endif

#define CASINO_SCRIPT_ROWS 18

#if REGION <= REGION_JAPAN
/* the table 1ST_READ.BIN's stage_scripts names for the stage */
extern const struct script_row casino_script_table[CASINO_SCRIPT_ROWS];
#else
/* the tables, one per text language, that 1ST_READ.BIN's stage_scripts
 * names for the stage */
extern const struct script_row casino_script_table[TEXT_LANGUAGES]
                                                  [CASINO_SCRIPT_ROWS];
#endif

#endif
