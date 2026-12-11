/* O YURE: a model that plays its action over and over */
#ifndef STG02_YURE_H
#define STG02_YURE_H

#include "system/task.h"

/* the object list's step. task needs TASK_WORK's record. it advances scl.x
 * of the motion's frames a step */
void windy_yure_step(struct task *task);

#endif
