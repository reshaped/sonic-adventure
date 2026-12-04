/* the four words Ninja caches when it loads the debug font, and the per-task
 * profiler entry points shared between task.c and overlay.c */
#ifndef ENGINE_DC_OVERLAY_H
#define ENGINE_DC_OVERLAY_H

#include <sg_xpt.h>

struct task;

void overlay_font_header(Uint32 *header);
/* TRUE while the TASKS readout page is active and task.c should time steps
 * and draws */
extern int overlay_timing;
void overlay_task_time(void (*call)(struct task *task), Uint32 began, int draw);

#endif
