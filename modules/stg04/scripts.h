/* Speed Highway's script table */
#ifndef STG04_SCRIPTS_H
#define STG04_SCRIPTS_H

#include "event/script.h"
#if REGION > REGION_JAPAN
#include "system/language.h"
#endif

#define HIGHWAY_SCRIPT_ROWS 19

#if REGION <= REGION_JAPAN
/* the table 1ST_READ.BIN's stage_scripts names for the stage */
extern const struct script_row highway_script_table[HIGHWAY_SCRIPT_ROWS];
#else
/* the tables, one per text language, that 1ST_READ.BIN's stage_scripts
 * names for the stage */
extern const struct script_row highway_script_table[TEXT_LANGUAGES]
                                                   [HIGHWAY_SCRIPT_ROWS];
#endif

#endif
