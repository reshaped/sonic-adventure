/* Twinkle Park's script table */
#ifndef STG03_SCRIPTS_H
#define STG03_SCRIPTS_H

#include "event/script.h"
#if REGION > REGION_JAPAN
#include "system/language.h"
#endif

#define TWINKLE_SCRIPT_ROWS 19

/* 1ST_READ.BIN's stage_scripts points at this table for the stage */
#if REGION <= REGION_JAPAN
extern const struct script_row twinkle_script_table[TWINKLE_SCRIPT_ROWS];
#else
extern const struct script_row twinkle_script_table[TEXT_LANGUAGES]
                                                   [TWINKLE_SCRIPT_ROWS];
#endif

#endif
