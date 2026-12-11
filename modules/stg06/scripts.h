/* Sky Deck's script table */
#ifndef STG06_SCRIPTS_H
#define STG06_SCRIPTS_H

#include "event/script.h"
#if REGION > REGION_JAPAN
#include "system/language.h"
#endif

#define SKY_DECK_SCRIPT_ROWS 16

#if REGION <= REGION_JAPAN
/* the table 1ST_READ.BIN's stage_scripts names for the stage */
extern const struct script_row sky_deck_script_table[SKY_DECK_SCRIPT_ROWS];
#else
/* the tables, one per text language, that 1ST_READ.BIN's stage_scripts
 * names for the stage */
extern const struct script_row sky_deck_script_table[TEXT_LANGUAGES]
                                                    [SKY_DECK_SCRIPT_ROWS];
#endif

#endif
