/* the non-matching code's calls and state that the game reaches. ninja.h
 * and frame.h include it under NONMATCHING. it includes
 * engine/dc/dreamcast.h, which declares the Dreamcast engine's part.
 * chord.h declares what passes between port.c and a machine's overlay */
#ifndef SYSTEM_PORT_H
#define SYSTEM_PORT_H
#ifdef NONMATCHING
#include <sg_xpt.h>
/* njtypes.h uses sg_xpt.h's types, so it comes after sg_xpt.h */
#include <njtypes.h>

#include "../../engine/dc/dreamcast.h"

struct motion;
struct shadow_place;
struct task;

/* put name, a function a change adds, in a section of its own. tools/ld.py
 * places it after the image's other code, ahead of only what a kernel.txt
 * cold row names. it moves no code ahead of it, but moves with any that
 * changes size outside the kernels' windows. GCC's clones of the function
 * go there too */
#ifndef __APPLE__
#define LINKED_LAST(name) __attribute__((section(".text_last." #name)))
#else
/* a Mac's clang takes no section of an ELF object's, and no ld.py links it */
#define LINKED_LAST(name)
#endif
/* put name, a datum a change adds, in a section of its own. tools/ld.py
 * places it after the image's other data, ahead of only what a kernel.txt
 * cold row names. it moves no datum ahead of it. ld.py keeps it off the
 * operand cache's sets of a kernel's literal pool that points into it. the
 * pools of the kernels that kernel runs with stay off its sets too. ld.py
 * moves the last data on by whole lines to do so */
#ifndef __APPLE__
#define LINKED_LAST_DATA(name) __attribute__((section(".data_last." #name)))
#else
#define LINKED_LAST_DATA(name)
#endif

/* the port's toggles, each off at boot. chord.h's port_chord flips them */
enum port_toggle { TOGGLE_READOUT, TOGGLE_WIDE, TOGGLE_FAST, TOGGLES };
/* TRUE where a toggle is on: the timing readout shows, or 16:9 or 60 fps
 * is asked for. frame_end asks 60 only where the game's frames may
 * split, each showing two pictures */
extern int port_toggles[TOGGLES];
/* TRUE once the player has set a toggle since boot, by the chord or one of
 * the PC's settings. a save's load leaves such a toggle as it stands */
extern int port_chosen[TOGGLES];
/* fade a black curtain over the game in where on is TRUE, and out where it
 * is FALSE. while draw_off is TRUE it falls at once. the readout and the
 * note that names a toggle as it flips show over it */
void port_curtain(int on);
/* TRUE where port_curtain_advance last found the curtain faded all the way
 * in, before it moved the fade on */
int port_curtain_shown(void);
/* fade the curtain a frame further. frame_end calls it once a frame. while
 * draw_off is TRUE it does nothing */
void port_curtain_advance(void);
/* TRUE where the frames to come want the split: the game asked 60 and the
 * engine applied it. present.c's pacing gives or holds the split by frame */
extern Int port_split_wanted;

/* 16:9's window and the 2D draws' pivot, the game's part of the rule
 * engine/dc/dreamcast.h gives for 16:9's aspects. sdk/ninja/njGlobal.c
 * defines the pivot and the cover.
 *
 * port_view_aspect is the window: how wide the game's tests of what is on
 * screen take it to be. it is the only 16:9 the rest of the game's logic
 * reads. five places read it: draw_in_view_any_step, enemy_on_screen,
 * draw_on_screen, npc_watch and the Sky Chase reticle's bounds. each answers
 * as SEGA's code would at that aspect, up to rounding. in play the window is
 * the picture's aspect, so objects in the wide sides act as in view.
 *
 * port_wide_anchor is the pivot the 2D draws squeeze x about. it is in
 * pixels from the screen's middle, where x is 320, and WIDE_MIDDLE at boot.
 * WIDE_LEFT and WIDE_RIGHT are the screen's left and right edges. a piece
 * that flies between pivots takes a pivot that travels with it, as
 * Knuckles' taken piece does. a layer that covers the screen, as a fade
 * does, keeps x, so that it stretches across it. one such layer is an
 * untextured polygon whose corners port_wide_covers finds at both edges.
 * any 2D draw while port_wide_cover is TRUE is another.
 *
 * a function that sets the anchor or the cover puts back WIDE_MIDDLE and
 * FALSE before it returns. present_run and present_draw start and end each
 * task's step and callback at WIDE_MIDDLE and FALSE. a child's step, which
 * its parent's step runs, starts and ends at what the parent set. so what
 * one task leaves set reaches no other's draws */
#define WIDE_MIDDLE 0.0F
#define WIDE_LEFT (-320.0F)
#define WIDE_RIGHT 320.0F
extern Float port_wide_anchor;
extern Int port_wide_cover;
/* the window's aspect, 1 or 3/4, which frame_end sets between frames */
extern Float port_view_aspect;
/* x on the screen, as Ninja projects a point, moved to where the window
 * takes it. it scales x's offset from _nj_screen_.cx by port_view_aspect,
 * and returns x itself at an aspect of 1 */
Float port_view_x(Float x);

/* frame_wait's call once the frame's wait ends. wait is when that wait
 * began, in syTmrGetCount's counts, and late the vsyncs the frame ran late.
 * it measures the frame, runs skip_frame and draws the overlay over this
 * frame. it readies the next frame's split and 16:9 */
void frame_end(Uint32 wait, int late);
/* the split frame, which 60 fps takes. a frame of play runs its steps as
 * SEGA's 30 fps runs them, and shows two pictures. the first is what step 0
 * drew, shown at the frame's middle vsync. the second follows the last step
 * and draws as SEGA's pause draws. a picture must change nothing a step
 * reads.
 *
 * frame_redrawing is TRUE while the port draws a picture the shipped frame
 * doesn't: the second picture's pass. to keep that rule, the pass keeps
 * rand()'s state and puts back each task's work after its callback. it puts
 * back a player's motion, record and shapes too. ahead of a callback it may
 * give the work's ang, pos and scl, and its tick, timer and vars, as the
 * task's last step found them, as present_draw says. the work it puts back
 * is the frame's last. across a callback it may hold a block the task
 * names by present_read as the task's last step found it, and it puts the
 * frame's last bytes back as that callback ends. across its callbacks it
 * holds each block present_found kept as the step that named it found it,
 * and puts the frame's last bytes back after them. while it is TRUE, SEGA's
 * entries that register a collision or make a particle do nothing. so do
 * those that play a sound, clear a touch or end a placement */
extern int frame_redrawing;
/* value as the second picture's pass draws it, where a draw the shipped game
 * makes on a frame's first step alone steps value on by step after it
 * draws: half a step back. the first picture showed value a step back, and
 * the next first picture shows it as the frame left it, so the pass shows
 * it halfway between the two. it gives value itself outside the pass, and
 * where value lies below half a step, as it does where the draw started it
 * over at 0 in the frame. value and step are floats, and step is above 0. a
 * draw passes it no value that a later step changes too, or that starts
 * over anywhere but 0. outside the pass it costs a test of frame_redrawing.
 * it reads value and step more than once */
#define HALFWAY_BACK(value, step)                                              \
    (frame_redrawing && (value) >= (step) * 0.5F ? (value) - (step) * 0.5F     \
                                                 : (value))
/* TRUE from a frame's first picture until the next frame's step 0 ends. a
 * next frame that runs no stage loop ends it at its own end. while it is
 * TRUE, the act's hook and the sound server run at each vsync */
extern int frame_split;
/* TRUE where frame_split is and step 1's models and sprite_draw_3d's
 * sprites draw for the second picture. it is FALSE where that picture may
 * take a camera pose between the first's and camera_work's. step 1's draws
 * take step 1's view, so they draw nothing then. the pass draws each task
 * step 0 drew for in their place, but for the sprites present.c refuses */
extern int frame_later_draws;
/* TRUE on a step whose draws reach a picture */
#define FRAME_DRAWS()                                                          \
    (frame_step == 0 || (frame_later_draws && frame_step == 1))
/* draw_model and draw_tree skip the transforms on a hidden event too. */
#define FRAME_DRAWS_MODELS() (FRAME_DRAWS() && !event_skipping)
/* the stage loops' call after each step. after step 0 of a split frame it
 * shows the first picture at the frame's middle vsync. that picture replays
 * the last frame's 2D and sprites from after its step 0 */
void present_step(void);
/* the stage loops' call after their last step. it draws the second picture
 * where the first showed. it drops that picture where the pass or a record
 * doesn't fit. it drops it too where the camera moved over step 0 alone */
void present_second(void);
/* the stage loops' call past present_second, once a frame, which draws the
 * hud by draw as a layer, as present_layer says. after a split frame's pass
 * the next first picture replays none of the 2D draw makes: it calls redraw
 * with draw in its place instead, ahead of the 2D the main loop draws after
 * the hud, the fade's cover and NOW SAVING among it. it does so where draw
 * made no 2D too. redraw draws the hud by draw from what that frame's step 0
 * left, and puts back what draw changes of the hud's state. it runs as
 * present_layer's PICTURE_FIRST does, between step 0 and step 1, outside the
 * pass, where the entries the pass holds back act in play. so redraw leaves
 * nothing a step reads changed, but for rand()'s state, which the first
 * picture puts back after it. elsewhere the 2D draw makes is kept as any
 * later 2D is */
void present_hud(void (*draw)(void), void (*redraw)(void (*draw)(void)));
/* the pictures a layer's emit draws for, as present_layer says */
enum present_picture {
    /* the draw the shipped game makes, where it makes it */
    PICTURE_SHIPPED,
    /* the second picture of the frame that drew the layer by step 0's end */
    PICTURE_SECOND,
    /* the next frame's first picture, after a split frame that drew the
     * layer past step 0 */
    PICTURE_FIRST
};
/* a game source's call where it draws a layer: 2D drawn in one place from
 * values that move once a frame, as a fade's level does, or that the steps
 * move past the draw, as the hud's counts do. a picture that replayed that
 * 2D would show them a picture late. emit draws the layer for picture, from
 * value and what it reads. present_layer calls it once with PICTURE_SHIPPED,
 * which draws as the shipped game does, then and there. where the frame
 * keeps records outside the pass, by step 0's end or past it in a split
 * frame, it keeps a marker ahead of the 2D that call drew, the layer's span:
 * emit, value, the task whose step runs, which owns the layer, or none, and
 * Ninja's draw state. the picture that would replay the span calls emit in
 * its place instead, once, in that state and at the span's place among the
 * picture's 2D: PICTURE_SECOND in the second picture's tail, for a layer
 * drawn by step 0's end, and PICTURE_FIRST in the next frame's first
 * picture, for one drawn past it. nothing emit draws there is kept. a span
 * that drew nothing keeps its place, so that picture may show the layer.
 * most is the most 2D draws emit makes for another picture. the time the
 * frame gives that picture prices the emit at the span's draws or at most,
 * whichever is more, so a span that drew less than the layer it may show
 * still takes that layer's room.
 *
 * emit for another picture draws from value, the frame's state and what that
 * picture samples, and writes nothing a step reads: what it works out it
 * keeps in locals. a value that moves once a frame it draws halfway between
 * the two first pictures, each of which shows the side of the move its
 * shipped draw read. PICTURE_FIRST's call runs between step 0 and step 1,
 * outside the pass: frame_redrawing is FALSE there, so the entries the pass
 * holds back act as on a step, and an emit that registers a collision, makes
 * a particle, plays a sound or ends a placement does so in play. the first
 * picture puts rand()'s state back after it, as the pass does. emit makes no
 * present_layer call.
 *
 * a marker lasts to the frame's end for a layer drawn by step 0's end, and to
 * the next first picture for one drawn past it. a span whose owner was
 * deleted replays as that task's 2D does, with no call of emit, and replays
 * nothing where the owner had a destructor. so an owned layer's emit may lie
 * in a module whose unload deletes the owner. a layer with no owner whose
 * emit lies outside 1ST_READ.BIN's code keeps no marker: present_layer calls
 * emit once, and the other picture replays its 2D as any 2D. a marker that
 * finds no room fills the 2D's store, which holds the split off as a 2D draw
 * that finds none does, so no picture replays a span for want of its marker.
 * at 30 fps, in the pass, past step 0 of a frame that doesn't split, and on a
 * split frame's step 1 between present_untimed's begin and end, whose 2D is
 * the second picture's own, present_layer calls emit once and keeps nothing */
void present_layer(void (*emit)(enum present_picture picture, Uint32 value),
                   Uint32 value, Int most);
/* what a frame ending showed. each HELD_ is why a frame that wanted the
 * split showed no second picture. a frame held for more than one reason
 * takes the first of HELD_LATE to HELD_SPARE that holds */
enum present_shown {
    /* port_split_wanted is FALSE, or no stage loop ran */
    SHOWN_UNWANTED,
    SHOWN_BOTH, /* both pictures, on time or late */
    /* none below held it: the split is engaging, or draw_off or the frame's
     * pacing held it */
    HELD_NONE,
    HELD_LATE, /* the frame ran late */
    HELD_STOPPED, /* the pass stopped */
    HELD_DROPPED, /* present_second dropped the picture for another reason */
    HELD_FULL, /* a store ran out, in this frame or as the split ended */
    HELD_FIRST, /* step 0 ran past its half */
    HELD_PVR, /* the PVR couldn't take the first picture on time */
    HELD_SECOND, /* step 1 and the pass wouldn't fit the frame's second half */
    HELD_BITMAP, /* a bitmap waited for its upload */
    /* frames fit without the room to spare that engages the split. the split
     * stays off while they do */
    HELD_SPARE,
    SHOWNS
};
/* what the frame ending showed, before present_end. late is as present_end
 * takes it */
enum present_shown present_shown(int late);
/* the stores a split frame keeps its records in. each but STORE_REWINDS
 * holds the split off where it runs out */
enum present_store {
    /* step 0's draws, and the blocks present_found keeps past step 0. a
     * block that finds no room there holds no split off, but
     * present_figures gives the store as full, and counts the block */
    STORE_DRAWS,
    STORE_SPRITES, /* the later steps' njDrawSprite3D sprites */
    STORE_FLATS, /* both halves' 2D */
    STORE_MARKS, /* the tasks the second picture marks */
    STORE_SHAPES, /* a player's shapes */
    STORE_SHADOWS, /* step 1's shadows */
    /* the slots of the tasks whose callback the pass may give what their
     * last step found, as present_draw says. it runs out where such a task
     * finds no slot. that task's callback then finds the frame's last work,
     * and both pictures still show. it runs out too where the block such a
     * task names by present_read finds no room. that block then draws as
     * the frame left it */
    STORE_REWINDS,
    STORES
};
/* the frame ending's figures for the readout. its times are in
 * syTmrGetCount's counts */
struct present_figures {
    Uint32 step0; /* step 0's time, as present_step measures it */
    /* when the frame's last step past step 0 ended, as present_step found
     * it. a frame of one step leaves it as an earlier frame set it */
    Uint32 later_end;
    Uint32 pass; /* the second picture's pass's time, 0 where none ran */
    Uint32 ta; /* the last transfer's length, as step 0's end found it */
    /* the store that ran out as the split last ended, or STORES where none
     * holds the split off. a full store holds it off for 30 frames at first,
     * and twice as many at each overflow after, up to 480. a frame that
     * doesn't want the split or runs no stage loop ends the hold sooner. it
     * is never STORE_REWINDS */
    int out;
    /* the percent of each store's room this frame took, 100 where it ran
     * out */
    Uint32 full[STORES];
    /* the blocks present_found found no room for this frame, each drawn as
     * the frame left it */
    Uint32 unfound;
};
/* fill figures for the frame ending, before present_end. it returns FALSE,
 * and fills nothing, where no stage loop ran */
int present_figures(struct present_figures *figures);
/* frame_wait's call before it renders. where present_second dropped a split
 * frame's second picture, it holds the first. it then uploads the queued
 * bitmaps, as the frame would, and waits out the vsync a flip would. it
 * returns TRUE where it holds the first picture, and else FALSE */
int present_hold(void);
/* the counts this frame's first picture's flip waited, which the frame's
 * busy time leaves out. the flip waits for no vsync. a console's waits
 * until the TA has the picture's lists and the next slot's bank is free, as
 * engine/dc/owner.h's owner_flip_on says, and a host's for nothing. 0 in a
 * frame that doesn't split */
Uint32 present_idle(void);
/* frame_end's call once a frame, late the vsyncs the frame ran late. it
 * ends the frame's records, draws the overlay over its picture and plans the
 * next frame. that frame may split where port_split_wanted is TRUE, a stage
 * loop ran and the split is engaged. three frames in a row that fit with a
 * fourteenth of a vsync to spare engage it. a frame misses where it ran
 * late, where its pacing held it to one picture for time, or where its
 * second picture dropped for time. a frame that misses ends the split where
 * another missed within the split's last 30 frames */
void present_end(int late);
/* task.c runs task's step through it. a game source also passes it a draw it
 * makes for task in another task's step, a draw by name. each run keys the
 * draws it makes to task. on step 0 of a frame keeping records, it marks task
 * where the step sent its own draw. it times the step too, less the runs of
 * present_run inside it. present_draw takes the mark as task's step drawing on
 * step 0. a run whose task is deleted before the run returns marks no task,
 * though one made since takes the task's slot. around the own step of a task
 * with a callback, a work and no child, and no parent whose callback the pass
 * calls, it may also copy the work, with timer 1 stopped: on step 0 of a frame
 * keeping records, to learn which of its fields the step draws and then
 * changes, and on a split frame's later steps, for a task step 0 armed, to
 * keep them for present_draw. such a step's present_read copies the block it
 * names the same way. the copy reads the whole struct task_work as the step
 * begins, before anything says the pass will call the callback, so such a
 * task's work is whole. a step that lets its work go, or takes another for it,
 * gives its task no earlier work that frame. a draw by name that follows
 * task's own step on step 0 shows a work that step has changed, so
 * present_draw then gives task's callback no earlier one. it does nothing in
 * the second picture's pass */
void present_run(struct task *task, void (*step)(struct task *task));
/* task.c's draw of task by draw, which may be null. the second picture's
 * pass leaves a task that drew on step 1 to those draws. where its step drew
 * on step 0, the pass calls its callback. where it has none, or its callback
 * is its step, the pass replays those draws instead. it calls no killed
 * task's callback. it replays a killed task's 2D and njDrawSprite3D's
 * sprites only where the task has no destructor.
 *
 * a callback the pass calls finds task's work as the frame left it, but for
 * two parts of it, which the callback may find as task's last step found
 * them, whatever task keeps there. the pose is its ang, pos and scl. the
 * wider set is its tick, its timer and its vars. so a task whose step draws
 * and then moves, counts or scrolls by them shows a new picture each time.
 * the work's mode, submode, id, flags, collision and event, task's other
 * records and its statics are the frame's last, a step past those parts,
 * but for a block the callback names by present_read and the bytes a step
 * names by present_found, as those calls say. a callback must draw rightly
 * from either. one that steps the frame's last tick, timer or vars back to
 * what the last step drew asks present_rewound whether the pass has given
 * them so.
 *
 * a task takes the earlier pose only where each of present_record's draws
 * and each shadow of its step 0 found the pose unmoved and the step then
 * moved it, and as a rule from the frame after it starts to move. it takes
 * the wider set too only where each of those draws and shadows found both
 * parts as the step did, and the step then changed a field of the wider
 * set. a step that changes a field of either part ahead of a draw, as one
 * that counts and then draws does, so keeps the frame's last tick, timer
 * and vars. the wider set goes whole or not at all. it doesn't go where the
 * submode changed in the frame, where the last step changed a field of
 * either part that step 0's step left alone, or where a word of the vars
 * that changed addresses RAM. a player takes neither part. nor does a task
 * with a child, a child of a task whose callback the pass calls, a task
 * whose step or mode changed in the frame, one whose step moved a player's
 * work, or one whose step called present_plain. nor does a task that finds
 * none of STORE_REWINDS's slots left, or whose step let its work go or took
 * another in the frame. present.c's struct rewind and rewind_give say the
 * rest.
 *
 * the pass keeps the task's work whole ahead of its callback, and a
 * player's motion, record and shapes, and writes them back through the
 * task's pointers as the callback ends. so a task with a callback has a
 * whole struct task_work or none, a player with a record has a motion, and
 * a callback frees and replaces none of those records: it changes their
 * bytes alone, which go back */
void present_draw(struct task *task, void (*draw)(struct task *task));
/* TRUE while the second picture's pass calls task's own callback and has
 * given its work the tick, the timer and the vars that task's last step
 * found. FALSE where the callback finds the frame's last of them, though its
 * pose may be the earlier one. a callback that steps the frame's last tick,
 * timer or vars back to what the last step drew does so only where it is
 * FALSE. a callback that draws another task through present_draw finds its
 * own answer again once that call returns */
int present_rewound(const struct task *task);
/* a step's call for its own task: in this frame the pass gives the task's
 * callback no earlier pose and none of the wider set, as present_draw names
 * them. a step calls it on each step where its task draws from a record the
 * pass can give no earlier value of, and the callback would show that
 * record a step past the work, as a Sky Deck shell's trail would lead the
 * shell. it does nothing for a task whose step present_run copies no work
 * around, and nothing in the pass. timer 1 stops across its writes */
void present_plain(void);
/* a game source's call for task, whose draws read bytes outside its work:
 * block, bytes long, as a floating item box's draw reads its panel's turn
 * from its record. the kind makes the call from task's own step ahead of
 * the step's draws, and from task's callback ahead of its reads: the draws
 * that follow read these bytes too. the second picture's pass can then
 * give the callback the block as the draws of task's last step would have
 * read it, as present_draw gives it the pose.
 *
 * the block takes the pose's rule, by a verdict of its own. on step 0 of a
 * frame keeping records, the step's watch keeps the block as the step's
 * first call finds it, with timer 1 stopped. task is armed for it where
 * each later call, and each of present_record's draws and each shadow of
 * that step, found it so, one of them a draw or a shadow, and the step
 * then changed it. so it is armed as a rule from the frame after the block
 * starts to change, and whatever the step does to the pose. on a later
 * step of a split frame, the call keeps the block of a task armed so, as
 * that step's draws would read it. in the pass, the call from task's own
 * callback exchanges the block with what task's last step kept, and
 * present_draw puts the frame's last bytes back as the callback ends,
 * whatever the callback wrote there after its call. a callback's write ahead
 * of the call stays, as its write to any other record does, and so does one
 * after a call where the pass gives no block, as below. so a callback writes
 * nothing there that a step reads: what it works out for the picture alone
 * it keeps in locals.
 *
 * block lies on a 4-byte boundary, and bytes is a multiple of 4. the caller
 * keeps block readable until the step that names it ends, and writable
 * until present_draw puts it back after the callback that names it.
 * present.c reads through no address past the frame that named it, so a
 * kind whose record is freed just makes no call. a step that frees the
 * record it named calls again first, with a null block. a task names one
 * block. a kind whose draws read more moving state than a block holds
 * calls present_plain.
 *
 * the block goes by its own verdict, beside the pose's and the wider set's, so
 * a task armed for its block alone finds the frame's last work whole and the
 * block as its last step's draws read it. the pass gives no block where
 * present_draw's tests leave task's callback nothing of its slot, as they
 * leave a player's, a task's with a child, or one's whose step or mode changed
 * in the frame. nor does it where the submode changed in the frame, where
 * task's last step made no call, where the callback names another block or
 * length than the steps did, or where a word of the block that changed
 * addresses RAM. it gives the block once a pass, to the first call of task's
 * callback that names it, and puts the frame's last bytes back as that call
 * ends. a call of task's callback made inside that one, as a callback that
 * call draws through present_draw may make, finds the block as that call has
 * it, and puts nothing back. a call after it finds the frame's last bytes. so
 * a callback that draws another task through present_draw may still name its
 * own block after that call, unless that call draws task again: the inner call
 * then takes the block, and puts the frame's last bytes back as it ends. a
 * block the steps can't keep is refused: a null or empty one, one off a 4-byte
 * boundary, a second one in a step, a later step's that step 0 didn't name,
 * and one that finds no room in the 2 KB a frame's blocks share. each of
 * these leaves the block as the frame left it, and the pose and the wider set
 * as present_draw gives them with no call. it does nothing but in task's own
 * step where present_run copies its work, and in task's own callback in the
 * pass: at 30 fps it returns after two tests */
void present_read(struct task *task, void *block, Uint32 bytes);
/* TRUE while the second picture's pass calls task's own callback. FALSE
 * outside the pass, and while another task's callback draws task, as
 * Twinkle Park's mirrors do. the pass puts a task's work back only around
 * its own call of the task's callback, so a callback that writes its work
 * for the picture tests this */
int present_drawing(const struct task *task);
/* task_destroy's call, before the next task made can take task's slot. the
 * split frame's records then name task no more. where task's step runs as it
 * is called, that step marks no task made in its slot, as present_run says. no
 * picture replays its draws where it has a destructor, which may release what
 * they take. else the pictures still replay its 2D and njDrawSprite3D's
 * sprites, but those a sprite its step drew on step 1 between
 * present_untimed's begin and end stands for */
void present_forget(struct task *task);
/* the owned 3D draws' call before their work, begin TRUE, and after it,
 * begin FALSE. a game source calls it around a draw it adds to step 1 too.
 * the shipped game skips step 1's draws. on step 1 of a split frame, timer 1
 * stops from the outermost begin to its end. so timer 1 times the step for
 * SEGA's extra step as at 30 fps.
 *
 * a game source adds such a draw where FRAME_DRAWS says, so that the second
 * picture shows what the task's own step 1 found. it does so for a task
 * with no callback, whose step 0 draws the pass would replay. it does so
 * too for one that draws before it moves from a record the pass gives no
 * earlier value of. a model drawn between the calls keeps the pass off the
 * task: it calls no callback of the task's, and replays none of its step 0
 * models. a sprite njDrawSprite2D or njDrawSprite3D draws between them is
 * the second picture's own, as present_sprite says. njDrawSprite3D's stands
 * for each njDrawSprite3D sprite its task drew on step 0, and
 * njDrawSprite2D's for all the 2D its task drew there, where step 1 deletes
 * the task after it too. so the task draws between the calls each of those
 * it shows. 2D of another kind drawn between them is kept as any step 1's
 * 2D is, and shows twice. a write between the calls that a step reads stays
 * behind a test for step 0.
 * where FRAME_DRAWS is FALSE on step 1 the source draws nothing there, and
 * the pass draws the task by its callback or by the replay of its step 0
 * draws */
void present_untimed(int begin);
/* a step's call ahead of its writes to block, bytes long, where a task that
 * steps ahead of the caller's draws from those bytes, or the caller's own step
 * does ahead of those writes. the land draws its models' materials and UVs,
 * and the tasks that cycle and scroll them step behind it. Hedgehog Hammer's
 * machine draws its targets, and then moves them. such a draw shows the bytes
 * as the caller's step ahead of it left them. the second picture's pass
 * follows the frame's last step, so it would show each state the next first
 * picture shows. on a later step of a split frame, present_found keeps the
 * bytes as the step finds them, with timer 1 stopped. the pass's callbacks
 * find them in block, and the frame's last bytes go back as those callbacks
 * end, ahead of the pass's tail. a later step's calls take the place of an
 * earlier step's, and a later step that makes none leaves the pass none of
 * them, so the pass draws what the frame's last step found. where that step's
 * calls name the same bytes, the callbacks find each byte as the first call
 * that named it found it. it does nothing on step 0, while frame_split is
 * FALSE, or in the pass. it keeps the bytes too where present_second then
 * drops the frame's second picture.
 *
 * name only bytes whose every draw in the pass is by the callback of a task
 * that steps ahead of the caller's, or by the caller's own callback where
 * its step draws them ahead of its writes. the callback of a task behind it
 * would draw them a step short. a task ahead of it that draws on step 1
 * itself reads them there as the caller is about to find them, the bytes the
 * pass gives. the pass's replay of a task with no callback follows the
 * callbacks, and reads the frame's last bytes. a caller that names several
 * blocks makes its calls between present_untimed's begin and end, so that
 * timer 1 stops across them all on step 1. the caller keeps block valid
 * until the frame ends. the pass leaves the blocks of a task deleted since
 * as the frame left them. it leaves so too a block that finds no room in
 * STORE_DRAWS, where the blocks are kept: both pictures still show, and
 * present_figures counts the block */
void present_found(void *block, Uint32 bytes);
/* As present_found, for all pairs of a mesh whose UVs scroll. Every draw
 * must read them through mesh->vertuv and leave them alone. The pass
 * lends the callbacks a copy by that pointer. The writer keeps the live
 * array, and the pass puts its pointer back before the replay. */
void present_found_uv(NJS_MESHSET *mesh, Uint32 pairs);
/* the shadow functions' call for each shadow they place. they draw by
 * Ninja's easy draws, which present_record never sees. so present.c draws
 * each task's shadows once a picture. a shadow draws on step 0. step 1 of a
 * split frame draws none, since a step may call the callback the pass
 * calls. present_shadow keeps each, with timer 1 stopped, for the task whose
 * step placed it. the pass draws the shadows its callbacks place. it then
 * draws those step 1 kept for each task whose callback placed none and that
 * wasn't deleted. a player is such a task, as is one the pass draws by what
 * its step drew */
void present_shadow(const struct shadow_place *place);
/* the draws the renderer owns, in this order: draw_model's and
 * draw_model_nested's models, then sprite_draw_3d's and njDrawSprite3D's
 * sprites. the five 2D draws 16:9 squeezes follow, then text.c's prints,
 * which it doesn't. present.c takes each kind from PRESENT_POLYGON_2D on as
 * 2D. it takes each before PRESENT_NJ_SPRITE as a model or sprite_draw_3d's
 * sprite */
enum present_kind {
    PRESENT_MODEL,
    PRESENT_SPRITE,
    PRESENT_NJ_SPRITE,
    PRESENT_POLYGON_2D,
    PRESENT_TEXTURE,
    PRESENT_TEXTURE_MEMLIST,
    PRESENT_POLYGON,
    PRESENT_SPRITE_2D,
    PRESENT_TEXT,
};
/* each owned draw's call as it begins, or a print's as it ends. what is the
 * model, sprite, vertices, polygon or the print's cells. count is their
 * count. a is a sprite's frame, a texture or a cell's side. pri and attr are
 * the draw's, or a print's 1/w and color. a picture to come may draw it
 * again. present.c copies the vertices or cells, or the sprite with its
 * frame. it keeps the model, the texture list and the palette by pointer.
 * the caller keeps them valid through the next frame's first picture. the
 * caller also keeps the model's bytes as they were, but for a model
 * present_welded names. it returns TRUE where the draw is to draw, and else
 * FALSE. it returns FALSE only in the second picture's pass. a 2D draw or
 * njDrawSprite3D's sprite draws nothing there where its task drew that kind
 * after step 0 */
Int present_record(enum present_kind kind, const void *what, Int count, Int a,
                   Float pri, Uint32 attr);
/* TRUE while the presenter is recording draws (!frame_redrawing &&
 * keeping != KEEP_NONE); lets hot model and sprite drawers skip out-of-line
 * presenter calls on 30 fps frames and during PASS redraws */
extern Int present_record_models;
/* call it after motion_weld where the task's step draws the welded models
 * and the task has no callback. it names the models motion's welds write,
 * which a later step writes again. on step 0, a kept draw of a named model
 * copies the model's points and normals. the second picture replays that
 * copy */
void present_welded(const struct motion *motion);
/* njDrawSprite2D's and njDrawSprite3D's present_record. in a picture's
 * replay, and until the first frame ends, it keeps nothing and returns TRUE.
 * it does so too for a sprite a task's step draws on step 1 of a split
 * frame between present_untimed's begin and end, the second picture's own.
 * it marks that task. for njDrawSprite3D's sprite, the pass replays none of
 * the njDrawSprite3D sprites the task drew on step 0, and the task's
 * callback draws none there. for njDrawSprite2D's, the same holds of the
 * task's 2D. else it returns present_record's answer. LOADER.BIN, which never
 * runs beside present.c, links Ninja's sprites without present.c. so
 * LOADER.BIN defines a present_sprite of its own, which keeps nothing */
Int present_sprite(enum present_kind kind, const void *what, Int count, Int a,
                   Float pri, Uint32 attr);
/* on a host, the count of the draws its adapter has taken. it leaves out
 * each model the game's own tests left out of view. a host keeps no display
 * lists, so present.c reads this where the Dreamcast reads the lists'
 * growth. port_sprites_sent counts njDrawSprite3D's sprites among them. it
 * runs on and wraps, so a count is a difference of two reads */
extern Uint32 port_draws_sent;

/* the shading the model draws take */
struct draw_shading {
    NJS_VECTOR dir; /* the light's direction in view space */
    NJS_VECTOR base; /* the light as draw_set_light gave it */
    const Uint32 *palette;
};
void draw_get_shading(struct draw_shading *shading);
void draw_put_shading(const struct draw_shading *shading);

/* TRUE from when the skip's curtain hides the scene until control comes
 * back. while it is TRUE, the rest of the event runs with each wait one step
 * long */
extern Bool event_skipping;
/* the steps the wait collapsed on this step stood for, less the one that
 * ran. each of events/shared/move.c's movers owes them. skip_frame zeroes
 * it */
extern int skip_owed;
/* frame_end's call before the curtain advances. a fresh press of Start on the
 * first pad lowers the curtain. it does so only while an event holds control
 * and no demo plays. once a frame has rendered it whole, event_skipping
 * turns TRUE. nothing then renders, the frames wait for no vsync, and the
 * music and voice streams stop. the skip ends, and the curtain lifts, as
 * control comes back */
void skip_frame(void);
/* event_wait's call at each step of its wait while event_skipping is TRUE.
 * left is the wait's steps left. each player an event runs to a target
 * stands at it. each mover owes the rest of the steps. it returns 1 as the
 * steps left, which ends the wait after this step */
int skip_wait(int left);

#endif
#endif
