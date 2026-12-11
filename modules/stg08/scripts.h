/* Ice Cap's script table */
#ifndef STG08_SCRIPTS_H
#define STG08_SCRIPTS_H

#include "event/script.h"
#if REGION > REGION_JAPAN
#include "system/language.h"
#endif

#define ICECAP_SCRIPT_ROWS 14

#if REGION <= REGION_JAPAN
/* the table 1ST_READ.BIN's stage_scripts names for the stage */
extern const struct script_row icecap_script_table[ICECAP_SCRIPT_ROWS];
#else
/* the tables, one per text language, that 1ST_READ.BIN's stage_scripts
 * names for the stage */
extern const struct script_row icecap_script_table[TEXT_LANGUAGES]
                                                  [ICECAP_SCRIPT_ROWS];
#endif

#endif
