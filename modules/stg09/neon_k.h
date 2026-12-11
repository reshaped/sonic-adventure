/* O NEON K: a neon sign whose board's faces change in phases, with a wheel
 * either side of the board that turns about y */
#ifndef STG09_NEON_K_H
#define STG09_NEON_K_H

#include "system/task.h"

/* the object list's step. task needs TASK_WORK's record. scl.x and scl.y
 * are the degrees the left and right wheels turn each step. each phase shows
 * for scl.z + 2 steps, scl.z truncated */
void neon_k_step(struct task *task);

#endif
