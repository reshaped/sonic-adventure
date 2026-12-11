/* O FUTAL, O FUTAM and O FUTAM2: ice lids (futa) that break when struck */
#ifndef STG08_FUTA_H
#define STG08_FUTA_H

#include "system/task.h"

/* the object list's steps. unless its task is out of range, each takes a
 * record from the heap. outside the set editor, it also takes a world
 * object. it tests neither for null */
void futa_m_step(struct task *task);
void futa_m2_step(struct task *task);
void futa_l_step(struct task *task);

#endif
