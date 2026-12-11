/* data player.c's code reads that US 1.005 links apart from player.c's own:
 * it follows target.c's data and precedes screen.c's, though player.c's
 * code precedes target.c's. no code of its own. player.c declares each
 * datum extern for itself, so none is static */
#include <sg_xpt.h>

#include "effect/dust.h"
#include "hud/hud.h"

/* TRUE once player_collide_world finds WORLD_NO_SLOPE ground among the
 * world objects it gathers near the player. it stays FALSE while
 * event_in_control holds */
/* NOLINTNEXTLINE(misc-use-internal-linkage) */
Bool no_slope_near = FALSE;

/* the foot and head heights player_step_up takes for slot 5 while
 * no_slope_near is TRUE, in place of 4.0 and the ball's radius */
/* NOLINTNEXTLINE(misc-use-internal-linkage) */
Float step_up_foot = 5.2F;
/* NOLINTNEXTLINE(misc-use-internal-linkage) */
Float step_up_head = 4.0F;

/* what a board throws up: snow off Ice Cap's ground, and sand */
/* clang-format off */
/* NOLINTNEXTLINE(misc-use-internal-linkage) */
struct dust_params board_snow = {
    1.0F, 0.038F, 0.19F, 0.06F, 0.04F, {0.0F, 0.0F, 0.0F}, {0.0F, 0.0F, 0.0F},
    {0.8F, 0.4F, 0.4F, 0.4F}};
/* NOLINTNEXTLINE(misc-use-internal-linkage) */
struct dust_params board_sand = {
    1.0F, 0.038F, 0.19F, 0.06F, 0.04F, {0.0F, 0.0F, 0.0F}, {0.0F, 0.0F, 0.0F},
    {1.0F, 1.0F, 1.0F, 1.0F}};
/* clang-format on */

/* the seconds left to breathe, as a drowning player counts them down */
/* NOLINTNEXTLINE(misc-use-internal-linkage) */
struct hud_number air_number = {
    NUMBER_SCALED | NUMBER_CLAMPED,
    0,
    0,
    5,
    0,
    {0.0F, 0.0F, 0.0F},
    1.0F,
    0xffffff60,
};
