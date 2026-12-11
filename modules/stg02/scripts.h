/* Windy Valley's script table */
#ifndef STG02_SCRIPTS_H
#define STG02_SCRIPTS_H

#include "event/script.h"
#if REGION > REGION_JAPAN
#include "system/language.h"
#endif

#define WINDY_SCRIPT_ROWS 7

/* 1ST_READ.BIN's stage_scripts points at this table for the stage */
#if REGION <= REGION_JAPAN
extern const struct script_row windy_script_table[WINDY_SCRIPT_ROWS];
#else
extern const struct script_row windy_script_table[TEXT_LANGUAGES]
                                                 [WINDY_SCRIPT_ROWS];
#endif

#endif
