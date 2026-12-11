/* the bird and its family in the events: actors whose models weld the points
 * of their wing nodes to the body's as they play their motions */
#ifndef EVENT_BIRD_H
#define EVENT_BIRD_H

#include "system/task.h"

/* each creates an actor, as event_actor_create does, that welds its model
 * before each step of event_actor_step: the bird, and either bird of its
 * family. the family's two weld alike, and the events make the pink bird and
 * the gray with either one. creation must succeed, unchecked */
struct task *event_bird_create(void);
struct task *event_family_bird_a_create(void);
struct task *event_family_bird_b_create(void);

#endif
