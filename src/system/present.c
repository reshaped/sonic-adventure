/* the port's split frame, which the 60 fps toggle takes: a frame of play that
 * shows two pictures. its steps run as SEGA's 30 fps runs them. the first
 * picture is what step 0 drew, shown at the frame's middle vsync. the second,
 * after the last step, shows what step 1 drew. its pass then draws each other
 * task whose step drew on step 0, as SEGA's pause does. the pass calls the
 * task's callback. where the task has none or its callback is its step, the
 * pass replays its step 0 draws. the replay moves them to the second picture's
 * view. a task whose step drew only njDrawSprite3D sprites, on step 0 and
 * after it, takes no callback, whatever the steps it ran drew. its steps'
 * sprites stand for all it would draw.
 *
 * a task's step drew on step 0 where it made one of present_record's draws or
 * placed a shadow. it drew too where it grew the display lists past what its
 * nested present_run steps sent. Ninja's own draws and the land's grow them
 * so. step 1 runs at frame_step 1, where most draws return, so step 0 stands
 * for it. a task that starts to draw on step 1, as one made there does, shows
 * a picture late. a task that stops drawing there shows a picture longer.
 * either holds unless the task's callback tests the change.
 *
 * a callback finds its task's work as the frame's last step left it. a task
 * whose step moves it and then draws so shows a new pose in each picture.
 * one whose step draws and then moves would show each pose in two pictures:
 * the next step 0 draws the pose the pass drew. the pass so gives the
 * callback of such a task what its last step found as it began, and puts
 * the frame's last work back after it. it gives two parts of the work. the
 * pose is the nine words of its ang, pos and scl. the wider set is its
 * tick, its timer and the words of its vars. a gate that slides by a word
 * of its vars and a tube that turns by its timer so show a new picture each
 * time, as a gear that turns by its ang does. the pass gives no earlier
 * mode, submode, id, flags, collision or event: other tasks and the
 * collisions write those between a task's steps, and a callback's tests
 * read them as the frame left them. what a task draws from outside its
 * work, its other records and its statics, takes an earlier value only
 * where its kind names the bytes by present_read, as a paragraph below
 * says, and a task with no callback replays step 0's draws.
 *
 * a task takes each part on evidence. step 0 alone gives it, since a later
 * step's draws mostly return. a watch keeps the work as the task's step
 * finds it, and reads it again at each of present_record's draws and each
 * shadow of that step. where each found the pose unmoved and the step then
 * moved it, the step drew the pose its task had as it began, and the task
 * takes the pose. where each found the pose, the tick, the timer and the
 * vars all as the step began, and the step then changed a field of the
 * wider set, the step drew the whole of them so, and the task takes the
 * wider set too.
 *
 * a step that changes one of those fields ahead of a draw takes none of the
 * wider set. that draw read its field a step on, as the draw of a task that
 * counts and then draws reads its count, and the callback shows the field
 * rightly from the frame's last work. the game's callbacks and their tests
 * in the pass are written to that work: sai_draw steps the frame's last
 * tick back to the one its last step drew by. a field such a step changes
 * after its draws on one step it may change ahead of them on the next, as
 * the Egg Hornet sets its hurt count after its draw on the step a hit lands
 * and counts it down ahead of the draw on the steps after. so where a step
 * changes fields on both sides of its draws, step 0's order says too little
 * of the last step's. its task keeps what the pose's own rule gives it, the
 * pose alone or nothing, and its callback finds the frame's last tick,
 * timer and vars.
 *
 * the first step with such evidence names its task a candidate. the next
 * frame that keeps records watches each draw a candidate's step makes, and
 * arms the task. the later steps of a split frame keep the work an armed
 * task's step finds. as a rule a task so takes its first earlier work a
 * frame after it starts to move or count, and one whose step draws on both
 * sides of its move takes no pose. the wider set goes whole or not at all.
 * the pass gives none of it where the task's submode changed in the frame,
 * where a field step 0's step left alone changed from the last step on, or
 * where a word of the vars that changed addresses RAM. the pose goes all
 * the same where its own rule gives it, so a task with a slot is given at
 * least what the pose's rule alone gives it. candidates, struct rewind,
 * rewindable and rewind_give say which tasks' callbacks find the frame's
 * last work still: a player's and that of a task with a child among them.
 * a step whose task draws from a record the pass can give no earlier value
 * of asks for the frame's last work by port.h's present_plain, as a Sky
 * Deck shell does for its trail.
 *
 * each armed task takes one of REWIND_MOST slots, in the order step 0 runs
 * the steps, and the callback of a task that finds none finds the frame's
 * last work. a task armed for no pose, as a cannon that waits and only
 * counts is, takes a slot only while fewer than REWIND_COUNTS are taken.
 * so the first REWIND_MOST - REWIND_COUNTS tasks armed for their pose take
 * slots however many tasks only count, and each after them takes one while
 * one is left. the pose's rule alone would leave those tasks every slot. a
 * scene that arms more of them than that, among enough tasks that only
 * count, may so give fewer of them the pose than that rule would.
 * present_figures gives the readout how full the slots ran.
 *
 * a kind of task may draw from a record outside its work, as a floating
 * item box draws its panel's turn and a Kiki the frame of its action. its
 * draw names those bytes, a block, by port.h's present_read: in its step
 * ahead of the step's draws, and in its callback ahead of its reads. the
 * block takes the pose's rule, with a verdict of its own beside the pose's
 * and the wider set's. on step 0 the watch keeps the block as the step's
 * first call finds it, and reads it again at each later call and at each
 * draw and shadow it sees. where each found it so, one of them a draw or a
 * shadow, and the step then changed it, the step names its task a
 * candidate, and a candidate is armed for the block, whatever its step did
 * to its pose. a later step's call keeps the block of a task armed so, as
 * that step's draws would read it. so a step that writes the block ahead
 * of its draws and after them is kept rightly too. in the pass the
 * callback's own call exchanges the block with what the task's last step
 * kept, and the frame's last bytes go back as the callback ends, whatever
 * it wrote there after that call.
 *
 * a block goes only with its slot: each test that leaves a task nothing of its
 * slot leaves it the frame's last block. past those tests it goes by its own
 * verdict, so a task armed for its block alone finds the frame's last work
 * beside the earlier block. it goes once a pass, to the first call of the
 * callback that names it, and the frame's last bytes go back as that call ends.
 * a call of the callback inside that one finds the block as that call has it.
 * nor does it go where the submode changed in the frame, where the task's last
 * step named none or the callback names another, or where a word of it that
 * changed addresses RAM. a block that can't be kept draws as the frame left
 * it, and the pose and the wider set go as they would with no call. such a
 * block is null or empty, lies off a word's boundary, isn't the block step 0
 * named, or finds no room in reads, the store of READS_WORDS words that a
 * frame's blocks share. a task armed for a block alone takes a slot as one
 * that only counts does. the slots and the store keep a block's address for
 * one frame: nothing reads through an address an earlier frame named, so a
 * kind whose record is freed just makes no call.
 *
 * The land draws before the tasks that cycle its textures and scroll
 * its UVs. The second picture draws after the last step. By then the
 * writers have already moved on to the next frame's first picture.
 * Without a snapshot each scroll would stand still every other picture.
 *
 * A writer calls present_found before changing a block on each later
 * step. Only the last step's blocks matter. The pass installs their
 * earlier values for the callbacks and restores the live values before
 * the tail. A writer that draws its own block first can do the same,
 * as Hedgehog Hammer does for its targets.
 *
 * For a whole mesh present_found_uv saves the coordinates once. The
 * block the pass swaps is just the mesh's pointer to them. Both kinds
 * of entry use the room left in first_draws after step 0. If an entry
 * won't fit, both pictures still draw. The pass uses the live value
 * and present_figures counts the loss and reports the store as full.
 *
 * each picture also replays the 2D the other half of the frame drew, text.c's
 * prints among it. it replays too the sprites njDrawSprite3D drew there, moved
 * to the picture's view, those of no task's step among them. 2D and
 * njDrawSprite3D draw on every step in the shipped game. each picture so shows
 * what the shipped one shows. the later half runs to the frame's end. the next
 * first picture so replays too the 2D the main loop draws past the stage loop.
 * the memory card's NOW SAVING is such 2D. the hud, which the stage loops draw
 * past their last step, is drawn again instead, as a layer below: the loops
 * draw it by port.h's present_hud, and the next first picture draws it in its
 * place from what that frame's step 0 left. in the pass, a task's callback
 * draws no 2D where its step drew 2D after step 0. it draws no njDrawSprite3D
 * sprite where its step drew one after step 0. what its steps drew stands for
 * them. no picture replays a draw whose task has a destructor and was killed or
 * deleted. the destructor may release what the draw takes. a kept model that
 * step 0's welds wrote replays from a copy of it, its points and normals. a
 * later step writes the model again.
 *
 * a layer is 2D drawn in one place from values that move once a frame, as a
 * fade's level does, or that the steps move past the draw, as the hud's counts
 * do. a replay would show them a picture late. a game source draws one by
 * port.h's present_layer, which makes the shipped draw. where the frame keeps
 * records, outside the pass, it keeps a marker in that half's 2D ahead of the
 * 2D the draw made, the layer's span: up to step 0's end, and past it in a
 * split frame, but for a draw between present_untimed's begin and end, whose
 * 2D is the second picture's own. the picture that would replay the span
 * calls the layer's emit in its place instead, once, in the marker's state
 * and at its place: the second picture for a layer drawn by step 0's end, and
 * the next first picture for one drawn past it. emit draws the layer for that
 * picture, from what it reads. a span that drew nothing keeps its marker, so
 * the other picture may still draw the layer. a span whose owner, the task
 * whose step drew it, was deleted replays as that task's 2D does, and emit
 * isn't called. a layer with no owner whose emit lies in a module keeps no
 * marker, which nothing would retire as the module unloads. the markers go
 * with their half's 2D, at the frame's end and once the next first picture
 * has drawn.
 *
 * a step may draw for the second picture itself. a game source lets its
 * task's gated draw run on step 1 too, where port.h's FRAME_DRAWS says,
 * between present_untimed's begin and end. a task with no callback so shows
 * what its own step 1 found, in place of step 0's draws again. a model it
 * draws there keeps the pass off the task, as any model step 1 draws does.
 * a sprite njDrawSprite2D or njDrawSprite3D draws between that begin and
 * end is the second picture's own, one the shipped step 1 doesn't draw. no
 * first picture replays it. njDrawSprite3D's stands for the njDrawSprite3D
 * sprites its task drew on step 0, and njDrawSprite2D's for the 2D its task
 * drew there: the pass replays none of those, and the task's callback draws
 * none of that kind in the pass. where FRAME_DRAWS is FALSE on step 1, such
 * a step draws nothing there, and the pass draws its task as it draws any
 * other, by its callback or by the replay of its step 0 draws.
 *
 * a picture must change nothing a step reads. port.h's frame_redrawing says how
 * the pass keeps that rule. a callback that writes anything else a step reads
 * still breaks it. the first picture's layers' emits, the hud's redraw among
 * them, run between two steps, outside the pass, with rand()'s state kept
 * across them, as port.h's present_layer says.
 *
 * a value that SEGA's code changes once a frame, on step 0 alone, would
 * show each state in two pictures. the pass's callback finds the frame's
 * last, which the frame's first picture showed too where the step changed
 * the value ahead of its draw, and which the next first picture shows where
 * the step changed it after. logic that runs once a frame changes such a
 * value, and so does an animation that a draw made on step 0 alone
 * advances. the second picture shows a vsync after the first, so a game
 * source may draw such a value halfway. where the first picture showed it
 * before the change, the source draws it half the change back from the
 * frame's last, halfway between the two first pictures, as port.h's
 * HALFWAY_BACK does. where the first picture showed the change, it draws it
 * half the next change on. it does so in its callback while frame_redrawing
 * is TRUE, in its own draw on step 1 between present_untimed's begin and
 * end, or in a layer's emit. the presenter keeps nothing for it but a
 * layer's value: the source works the value out from what the frame left,
 * its kind's step, its own record, and what its step kept on step 0 in a
 * bounded store of its own, outside the game's heap, or in that value. it
 * draws from a local, from the work where present_drawing says the
 * pass puts it back, or from bytes it puts back itself, so no step reads a
 * halfway value. it draws the value as the frame left it where the value
 * jumped or started over. only floats, angles and a level a draw shows as a
 * bounded alpha, as the fade's, take halfway values. an angle's change is its
 * 16-bit difference, and a level rounds only as it draws. a frame that shows
 * one picture shows step 0's draws, which take each value as the shipped
 * game's do.
 *
 * the second picture takes the view the last step left, except where the
 * camera moves once a frame. a path camera poses itself on step 0 alone. the
 * main camera takes that pose on each step. camera_work so moves over the
 * later steps alone, and each pose would show in two pictures. a frame's
 * camera can stand over step 0 after the last frame's moved so. step 1's
 * models and sprite_draw_3d sprites then draw nothing, as port.h's FRAME_DRAWS
 * says. they would take step 1's view. the pass draws each task step 0 drew
 * for instead, but for the sprites present_record refuses. where the camera
 * then moves, the second picture takes the pose halfway between the first
 * picture's and camera_work's. a cut takes no halfway pose. step 1's other
 * draws, njDrawSprite3D's among them, keep step 1's view. a camera that moves
 * over step 0 alone showed its pose in the first picture. a pose past it would
 * be a guess, so the first picture holds.
 *
 * the shadow functions draw by Ninja's easy draws, which present_record never
 * sees. the second picture draws the shadows the pass's callbacks place. for
 * each other task it draws those its step placed on step 1, as port.h's
 * present_shadow says.
 *
 * for 16:9, present_run and present_draw put back the 2D draws' anchor and
 * cover around each step and callback.
 *
 * three rules pace it. the first picture shows where all of these hold. the
 * middle vsync is still ahead, with the first picture's room. the PVR can take
 * the picture on time. no bitmap waits for its upload. step 1 and the pass fit
 * the frame's second half, or the last frame's first picture held. step 0's
 * records and the last frame's later 2D and sprites all fit.
 *
 * the second picture shows where its records all fit and its pass ends in
 * time. the pass ends with its tail: step 1's shadows, step 0's replayed
 * draws, the particles and the 2D. its time leaves room for the TA, the PVR's
 * tile accelerator, to take in the lists it leaves. the pass takes each
 * callback to need what its task's step took on step 0. it stops before one
 * that would end late, and the first picture then holds.
 *
 * a run of frames that fit with room to spare engages the split. a frame
 * misses where it runs late, where its pacing holds it to one picture for
 * time, or where it drops its second picture for time: its pass stops, or its
 * tail ends past its deadline. a picture dropped for the camera or for a store
 * is no miss. a miss ends the split where another came within the split's
 * last SETTLE_FRAMES frames. the run's last frame must leave room too for the
 * first picture's replay of what it kept. so a scene that can't hold 60 fps
 * settles at 30, rather than switch by turns. a scene whose frames fit with
 * about that room regains 60 fps a few frames at a time. a held frame measures
 * no shares. after a frame fails the second half's test, the same shares test
 * the next. the split so rides out a lone late frame or miss of the first
 * half. it rides out a miss of the second half only where the next step 0 is
 * shorter. a frame after a dropped picture shows its first all the same, so
 * the split rides out a lone drop for time too, and ends at a second.
 *
 * a frame fits only where its own records and those the split last kept all
 * fit. only a frame that may split, or whose fit would engage the split, keeps
 * records. a scene whose records overflow in the split so holds it off, for
 * REFIT_FRAMES at first and twice as long at each overflow after, up to
 * REFIT_MOST. a frame that doesn't want the split or runs no stage loop ends
 * the hold sooner. a stage's load or pause runs none. while the hold lasts, no
 * frame keeps records.
 *
 * it carries four costs between frames. three are step 1's and the pass's
 * shares of step 0's time, and the pass's tail. only a split frame measures
 * them. while none does, they age back toward what a stage starts from, as
 * step1_share and tail_cost say. a frame that doesn't want the split or runs
 * no stage loop sets them back. the fourth is the TA's intake of the picture a
 * frame shows at its end. the next frame's step 0 measures it.
 *
 * timer 1 times the steps for SEGA's extra step. it stops across the port's
 * own work: the first picture, and step 1's draws, which shipped skips. it
 * stops too while a frame keeps a step's draw or a layer's marker, or forgets
 * a deleted task. it stops across the reads that time a planned step 0's
 * steps. it stops while a step's watch of its task's work begins and ends,
 * while a later step looks for an armed task's slot and keeps its work, and
 * across present_plain's writes. it stops while a later step keeps a block
 * present_found names, and while a step's present_read keeps or reads its
 * block. it runs on across the calls into that work, and across a layer's
 * shipped draw. it runs on across present_record's test for a draw with
 * nothing to keep, and present_layer's for a layer. it runs on across step
 * 0's tests of whether a task takes a watch, a later step's test of whether a
 * task may have a slot, and present_plain's and present_read's tests of
 * whether their task has a watch. 30 fps makes none of them but those two
 * calls' own. it runs on, too, across a split frame's step 1.
 * that step starts once the TA has the first picture's lists. so it spans the
 * middle vsync's interrupt, as 30 fps's step 1 does. it follows that
 * picture's work, which has taken lines of the caches. a planned frame whose
 * steps end near SEGA's limit can so take an extra step 30 fps doesn't.
 *
 * the sound server runs at each picture's vsync. step 0 sends its sounds as
 * step 1 starts. in a split frame that is ahead of the middle vsync. the
 * sounds so start at the same vsync as at 30 fps. make dc links this into
 * 1ST_READ.BIN after the image's sources.
 *
 * a host links it too. there syTmrGetCount's clock moves only at a vsync,
 * Kamui's statistics read zero and no TA takes lists. each frame so fits, and
 * the split engages as on a console whose frames all fit. a host keeps no
 * display lists, so its adapter counts the draws it takes in their place */
#ifdef NONMATCHING
#include <float_bits.h>
#include <kamui.h>
#include <kmistat.h>
#include <ninja.h>
#include <sg_xpt.h>
#ifdef DREAMCAST
#include <assert.h>
#include <sh4zam/shz_matrix.h>
#include <sh4zam/shz_mem.h>
#include <sh4zam/shz_xmtrx.h>
#include <stdint.h>
#endif
#include <shinobi.h>
#include <string.h>

#include "camera/camera.h"
#include "collision/collision.h"
#include "collision/ground.h"
#include "draw/model.h"
#include "draw/motion.h"
#include "draw/sprite.h"
#include "draw/text.h"
#include "effect/particle.h"
#ifdef DREAMCAST
#include "engine/dc/owner.h"
#endif
#include "main.h"
#include "player/player.h"
#include "sa_engine.h"
#include "sdk/ninja/njkamui.h"
#include "system/bitmap.h"
#include "system/frame.h"
#include "system/task.h"
#include "system/timer.h"
#include "system/util.h"

/* rand()'s state */
extern unsigned long _rnext;
/* the bitmaps that wait for their upload, which util.c's non-matching side
 * gives a name outside util.c */
extern int texture_queue_count;
/* Ninja's current view, its matrix stack's base and the stack's depth, which
 * njPopMatrix trusts */
extern NJS_VIEW *_nj_view_;
extern NJS_MATRIX *_nj_base_matrix_ptr_;
extern Sint32 _stack_size_;

/* camera_action_state where no camera action gives the view, camera.c's
 * ACTION_NONE */
#define ACTION_NONE 0
/* a move over a frame's later steps past either of these is a cut. the second
 * picture's pose doesn't span a cut. CUT_MOVE is along an axis: three steps at
 * player.c's limit of 16 a step. CUT_TURN is an eighth of a turn about one */
#define CUT_MOVE 48.0F
#define CUT_TURN 0x2000

/* _nj_current_texture where no texture is current, as Ninja starts it */
#define NO_CURRENT_TEXTURE 0xffffffff

/* timer 1's start register, and its bit that runs timer 1, as timer.c
 * names them. engine/tests/present.c gives a register of its own, for a host
 * that maps nothing at this address */
#ifndef TSTR
#define TSTR (*(volatile Uint8 *)0xffd80004)
#endif
#define STR1 0x02

/* frame_countdown as step 0 ends with the middle vsync still ahead. a
 * console's flip waited out the frame's first vsync, and a host's waits for
 * none */
#ifdef DREAMCAST
#define MIDDLE_AHEAD 1
#else
#define MIDDLE_AHEAD 2
#endif

/* the room in syTmrGetCount's counts that the first picture takes past step 0,
 * before the middle vsync. FIRST_ROOM, 0.76 ms, covers the overlay, the submit
 * and the lag of the frame's start behind its vsync. the rest of it is margin.
 * each sprite replayed adds SPRITE_ROOM, and each 2D draw FLAT_ROOM. a text.c
 * print adds CELL_ROOM for each of its cells besides. a layer's marker adds
 * FLAT_ROOM too, and its emit FLAT_ROOM for each draw of its span, or for each
 * of the layer's most where the span drew fewer: a layer that drew nothing
 * and shows again there takes its room. a first picture past its room can run
 * its frame a vsync late */
#define FIRST_ROOM (VSYNC_COUNTS / 22)
#define SPRITE_ROOM 8
#define FLAT_ROOM 4
#define CELL_ROOM 2
/* the room the second half keeps past the pass and the TA's intake of its
 * lists: 0.83 ms. it covers the hud, the fades, the overlay and the submit. it
 * covers too what follows the frame's wait, with a margin. it covers the lag
 * of the frame's start behind its vsync, from which the middle vsync is
 * counted. it keeps no margin for an error in the shares, the tail or the
 * intake. a pass whose shares misjudge the second half stops at its time, and
 * the first picture holds. a tail that ends past the room drops its picture.
 * so does a pass whose lists' intake outgrows the room left for it */
#define SECOND_ROOM (VSYNC_COUNTS / 20)
/* tail_price's room for a pass's tail past its draws: 0.17 ms. it prices each
 * draw as the first picture's room does */
#define TAIL_ROOM (VSYNC_COUNTS / 100)
/* the margin pvr_fits adds to the last render's length, since the next render
 * can be longer */
#define RENDER_ROOM (VSYNC_COUNTS / 10)
/* a whole step 0 in the shares' unit, 256ths of it */
#define WHOLE_SHARE 256
/* the pass's and step 1's shares of step 0 that a stage starts from.
 * second_fits takes their sum, which starts at a whole step 0. where a stage's
 * sum passes a whole step 0, its first pass stops rather than run late */
#define PASS_SHARE 160
#define STEP1_SHARE (WHOLE_SHARE - PASS_SHARE)
/* the frames in a row that fit with room to spare, which engage the split, and
 * that room. a frame spares it where it would fit with step 0 longer by
 * ENGAGE_ROOM, 1.19 ms. the frame that would engage the split spares the first
 * picture's replay of what it kept besides. three such frames, 0.1 s at 30
 * fps, engage it. a smaller room would let the split engage and end by turns.
 * the room costs frames that would show both pictures. a frame that misses
 * ends the split where another missed within the split's last SETTLE_FRAMES
 * frames. that is a second at 30 fps. the shares and the tail age by the same
 * second, as step1_share and tail_cost say */
#define ENGAGE_FRAMES 3
#define ENGAGE_ROOM (VSYNC_COUNTS / 14)
#define SETTLE_FRAMES 30
/* the frames a split its records overflowed stays off: a second at 30 fps,
 * twice that at each overflow after, up to REFIT_MOST, 16 seconds. a split
 * that runs REFIT_MOST frames with no overflow waits REFIT_FRAMES again */
#define REFIT_FRAMES SETTLE_FRAMES
#define REFIT_MOST (16 * REFIT_FRAMES)

/* the operand cache's line, and the unit of a store's entries, which a kept
 * draw's indexes count */
#define HELD_LINE 32
#define HELD_UNIT 16
/* the most draws step 0 keeps for the second picture: a pinball table of
 * Casinopolis's keeps over 400 sprites a frame. the most sprites the later
 * steps keep for the next first picture. the most views a list's draws are
 * made under */
#define FIRST_MOST 512
#define LATER_MOST 256
#define VIEWS_MOST 4
/* a store's bytes for each draw it may keep. a model's draw takes 176 at most:
 * itself, a state, a matrix and its shading. a sprite's takes 208, with its
 * copy in place of the shading. a store of sprites with their own state and
 * matrix fills at 12/13 of its most draws */
#define HELD_BYTES 192
/* a store lies on HELD_LINE, and store_take keeps each entry a multiple of
 * HELD_UNIT into it */
_Static_assert(HELD_UNIT % 8 == 0 && HELD_LINE % HELD_UNIT == 0 &&
                   HELD_BYTES % HELD_UNIT == 0,
               "a held matrix may lie off 8, where shz_xmtrx_apply_4x4 loads "
               "it by pairs");
/* each half's 2D draws, and the words their vertices take */
#define FLATS_MOST 96
#define FLAT_WORDS 1536
/* the slots of the tasks the second picture marks: one for each value
 * marks_slot hashes a task to. they take MARKS_MOST tasks, three quarters of
 * the slots, so a probe always meets an empty one */
#define MARKS_BITS 10
#define MARKS_SLOTS (1 << MARKS_BITS)
#define MARKS_MOST (MARKS_SLOTS * 3 / 4)
/* the most shapes the pass keeps for a player */
#define SHAPES_KEPT 8
/* the most shadows step 1 keeps for the pass */
#define SHADOWS_MOST 128
/* the slots of the tasks step 0 arms, whose callback the pass may give what
 * their last step found, one for each value rewind_slot hashes a task to.
 * they take REWIND_MOST tasks, 96, three quarters of the slots, as marks
 * does. a task armed for its pose takes a slot while one is left. a task
 * armed for no pose, for the wider set or a block, takes one only while
 * fewer than REWIND_COUNTS are taken, 64, half the slots. so the first 32
 * tasks armed for their pose take slots however many tasks only count. the
 * 33rd and each after it may find none where the pose's rule alone, which
 * arms no task that only counts, would leave it one. the callback of a
 * task with no slot finds the frame's last work, and present_figures gives
 * the readout the slots as full */
#define REWIND_BITS 7
#define REWIND_SLOTS (1 << REWIND_BITS)
#define REWIND_MOST (REWIND_SLOTS * 3 / 4)
#define REWIND_COUNTS (REWIND_SLOTS / 2)
/* the words of reads, the store of the blocks a frame's tasks name by
 * present_read: 2 KB. a floating item box names three words, a Kiki seven
 * and a Final Egg lamp that bursts 56, so the store takes seventy Kikis'
 * blocks, or nine lamps bursting at once. a block that finds no room draws
 * as the frame left it, and present_figures gives the readout the slots as
 * full */
#define READS_WORDS 512
/* a work's pose: its ang, pos and scl, nine words from ang on */
#define POSE_WORDS 9
#define POSE(work) ((Uint32 *)&(work)->ang)
/* a work's vars as words: three on the Dreamcast, and six on a host whose
 * pointers take two words each */
#define VARS_WORDS ((int)(sizeof(union task_vars) / sizeof(Uint32)))
#define VARS(work) ((Uint32 *)&(work)->vars)
/* a whole work in words */
#define WORK_WORDS ((int)(sizeof(struct task_work) / sizeof(Uint32)))
/* the fields of a work a watch tells apart, in a set: its pose whole, its
 * tick, its timer, and each word of its vars, which is FIELD_VARS shifted
 * left by the word's index. FIELDS_WIDER is each of the work's but the
 * pose. the work's mode, submode, id, flags, collision and event are none
 * of them, and the pass gives no earlier value of those. the tick shares a
 * word with the mode, the submode and the id, and the timer with the
 * flags, so each is read and given by its own name, never by its word.
 * FIELD_BLOCK is no field of the work: in a slot's late it stands for the
 * block the task's step named by present_read */
#define FIELD_POSE 0x1U
#define FIELD_TICK 0x2U
#define FIELD_TIMER 0x4U
#define FIELD_VARS 0x8U
#define FIELD_BLOCK 0x80000000U
#define FIELDS_WIDER (~(FIELD_POSE | FIELD_BLOCK))
_Static_assert((FIELD_VARS << (VARS_WORDS - 1)) < FIELD_BLOCK,
               "a word of the vars takes FIELD_BLOCK's bit");

/* a map of four parts, by the state below that holds each and what writes it.
 *
 * the records: what a step writes and a picture reads. present_end and
 * present_step alone set keeping. present_run and present_draw alone set
 * present_task. keep_record fills first_draws and later_draws by keep_draw,
 * and first_flats and later_flats by keep_flat. present_layer enters a
 * layer's marker in either by keep_flat, and alone sets its emit, value and
 * count. present_welded fills welded on step 0, and present_shadow fills
 * shadows on a split frame's step 1. present_hud alone sets hud's draw and
 * redraw.
 * marks_add enters each task in marks. step_measured alone sets measuring, to
 * the measure on its stack, and puts the outer one back as its step ends.
 * watch_begin alone sets watching, and step_first and step_taken, whose stacks
 * hold the watches, put the outer one back. watch_drew keeps in a watch's
 * drew, early and read what its task's draws found, and present_plain sets its
 * drew and read. step_first alone names a task in named, present_end alone
 * makes named the candidates, and present_step alone sets rewinding.
 * rewind_slot alone enters a task in rewind_tasks, and sets rewinds_full where
 * it has no slot left for one. it does both for rewind_arm, which alone fills
 * its slot in rewinds and sets its bit of armed. rewind_take keeps in the slot
 * the work a later step found. either voids a slot that breaks its rule, and
 * rewind_void that of a task deleted, drawn by name or made plain. read_watch
 * alone takes room in reads, for the block its watch's step named by
 * present_read, and sets the watch's block. step_first gives back the room its
 * own step took, so reads is empty as step 0 ends, and a later step's block
 * keeps its room to the frame's end. read_watch sets rewinds_full too, where
 * an armed task's block finds no room. found_take enters a block in
 * founds, in room first_draws' store has left once step 0 ends, and counts in
 * founds_lost a block that finds none. it gives the room of an earlier step's
 * blocks back, and present_second does where the frame's last step named
 * none. the pass reads first_draws, first_flats, shadows, marks, rewinds,
 * reads and founds, and show_first later_draws and later_flats.
 *
 * the copies: what may change before a replay. keep_draw and keep_flat copy a
 * draw's state, and a sprite and its frame. keep_draw copies the draw's matrix
 * and the view's, and a model's shading. welded_copy copies a welded model.
 * keep_flat copies the vertices or the cells. other models, texture lists and
 * palettes stay the caller's, as port.h's present_record says. present_end
 * empties first_draws, first_flats, welded, founds, marks, rewind_tasks, armed
 * and reads, and clears founds_lost, watching, rewinding, rewound and
 * rewinds_full. a slot of rewinds holds nothing once rewind_tasks names no
 * task for it, a block's address among it. where step 0 kept records, it makes
 * named the candidates and empties named.
 * present_forget clears a deleted task's marks and shadows, takes the task out
 * of each measure and each watch, voids its slot in rewinds and takes its
 * blocks out of founds' entries. it clears first_task where that is the task,
 * as present_step and present_end clear it, and as marks_first does once a
 * candidate's draw finds its pose unmoved. it keys the task's draws and 2D to
 * deleted_task or released_task. present_step empties later_draws, later_flats
 * and shadows as step 0 ends. it copies the camera's pose to first_pose, and
 * present_second to start_pose. camera_between alone writes between.
 *
 * what a picture puts back, and where. present_second alone sets
 * frame_redrawing, across the pass. show_first and present_second save Ninja's
 * draw state in saved by ninja_save, and put it back by ninja_restore.
 * draws_replay and draw_flats clear sprites_kept across a replay. records_keep
 * keeps a task's work before its callback, and a player's motion, record and
 * shapes. rewind_give then gives the work what its task's last step found of
 * its pose, tick, timer and vars, and sets rewound. records_put puts them back
 * after the callback, the frame's last work whole. rewind_draw sets giving,
 * across the callback of a task whose slot kept a block. it clears rewound
 * ahead of rewind_give, and puts back the outer callback's giving and rewound
 * as the callback ends. read_give exchanges that block with what the slot
 * kept, at the callback's present_read, and clears giving. rewind_draw puts
 * the frame's last bytes back as that call of the callback ends, and no call
 * inside it does. founds_put puts in each block of founds the bytes its step
 * found, ahead of the pass's callbacks, and the frame's last back after them.
 * present_second keeps _rnext, frame_step and the pose camera_between moves in
 * its locals. it puts them back after ninja_restore, before it clears
 * frame_redrawing. show_first keeps _rnext in a local across the first
 * picture, the layers' emits among it, and puts it back after
 * ninja_restore.
 * the pass marks HOLDS, DREW_FLAT, DREW_SPRITE and DREW_SHADOW for its tail
 * alone. present_sprite marks DREW_FLAT and DREW_SPRITE for the tail too, on
 * step 1, for a sprite drawn between present_untimed's begin and end.
 *
 * the pacing: what engages, holds or ends the split. present_step alone writes
 * step0_cost, last_ta and second_blocks. it alone sets frame_split and
 * frame_later_draws TRUE. of the four costs, it measures step1_share and
 * second_ta, and present_second pass_share and tail_cost. step_measured prices
 * each callback in marks. pass_stop tests the prices against pass_end, which
 * present_second alone sets. pass_stop sets stopped. present_second sets
 * dropped, which present_end hands on as holding. present_end alone writes
 * engaged, fit_run, calm, planned, records_fit and its wait. it alone sets the
 * shares back, and ages them by shares_age, which present_second restarts */

int frame_redrawing;
int frame_split;
int frame_later_draws;

/* what present_record keeps. KEEP_FIRST keeps the draws up to step 0's end,
 * and KEEP_LATER the 2D and njDrawSprite3D sprites after it */
static enum { KEEP_NONE, KEEP_FIRST, KEEP_LATER } keeping;
/* the task whose step present_run runs, or whose callback present_draw calls
 * in the pass, or null */
static struct task *present_task;

/* two of the costs carried between frames, each in 256ths of its frame's step
 * 0. step1_share is step 1's, from the first picture's flip, and pass_share
 * the pass's. only a split frame measures them, since step 1 draws only there.
 * a share scales with this frame's step 0, timed from the end of the last
 * frame's wait. the cost it gives so falls with step 0 as a heavy scene ends.
 * a frame that doesn't want the split or runs no stage loop sets each back to
 * its start. so each stage learns its own. a share past its start holds off
 * frames the start would split, and nothing measures it then. each
 * SETTLE_FRAMES after a pass last measured it, it so loses half its excess.
 * the shares that ended the split thus hold it off as it settles. a scene
 * whose second half grows lighter takes the split back within seconds. a share
 * under its start holds no frame off, and stays until the next split frame
 * measures it */
static Uint32 step1_share = STEP1_SHARE;
static Uint32 pass_share = PASS_SHARE;
static int shares_age;
/* this frame's step 0 in syTmrGetCount's counts, from the end of the last
 * frame's wait */
static Uint32 step0_cost;
/* the counts the last pass that ended took for its tail, and the frames since.
 * it stands for the tail for SETTLE_FRAMES. past that, tail_price stands for
 * it. so it does after a frame that doesn't want the split or runs no stage
 * loop */
static Uint32 tail_cost;
static int tail_age = SETTLE_FRAMES;
/* the counts the TA took for the last end picture, the picture a frame shows
 * at its end. the next frame's step 0 reads them as the last transfer's
 * length. a split frame's end picture is its second. another frame's is its
 * one picture, which shows what the second would. a second picture can take
 * the TA longer than its frame's first. while the pass runs, the last transfer
 * is the first picture's. the pass and second_fits so take the larger of this
 * and the last transfer. every end picture is measured, so no long intake
 * holds the split off past the next */
static Uint32 second_ta;
/* second_blocks is the 32-byte blocks of the lists the TA took in second_ta.
 * end_blocks is those of the end picture of the frame that ended last. it is 0
 * where that frame didn't want the split */
static Uint32 second_blocks;
static Uint32 end_blocks;
/* TRUE where the frame that ended showed an end picture. the next frame's step
 * 0 then measures second_ta */
static int end_shown;
/* what present_figures gives the readout, the port's on-screen timing display.
 * last_ta is the last transfer's length as step 0 ended. later_end is when the
 * last step after a step 0 ended. pass_cost is the counts the pass took, 0
 * where none ran */
static Uint32 last_ta;
static Uint32 later_end;
static Uint32 pass_cost;
/* fit_run counts the frames in a row that fit with ENGAGE_ROOM to spare while
 * the split isn't engaged. planned is TRUE where the frame running keeps the
 * records a split takes. present_end sets it where the toggle is on and the
 * split is engaged or one fit from engaging. a frame splits only after one
 * that kept its later 2D and sprites. the frame that engages the split so
 * keeps them, and the next can split. that frame's fit counts what keeping
 * them costs, which the frames before it don't pay */
static int engaged;
static int fit_run;
static int planned;
/* the frames of the split since one missed, up to SETTLE_FRAMES */
static int calm = SETTLE_FRAMES;
/* TRUE where the last frame that kept records while the split was engaged kept
 * them all. where they overflowed, the split ends, and records_fit stays FALSE
 * for refit_wait frames, so the split stays off that long. the next overflow
 * waits refit_next, and refit_calm counts the frames the split has run since
 * the last. the frame whose fit would engage the split keeps records too, but
 * leaves records_fit be. where they overflow, that frame doesn't fit, and
 * fit_run starts over. a frame that doesn't want the split or runs no stage
 * loop sets records_fit back to TRUE. while it is FALSE, held_store is the
 * store that ran out, which the readout names */
static int records_fit = TRUE;
static int held_store;
static int refit_wait;
static int refit_next = REFIT_FRAMES;
static int refit_calm;
/* stage_ran is TRUE where a stage loop ran step 0 this frame. first_fits is
 * TRUE where step 0, the first picture's replay room, and the last TA transfer
 * (ta_time) fit before the middle vsync. spare_fits is TRUE where both halves
 * fit with step 0 longer by ENGAGE_ROOM. later_kept is TRUE where the last
 * frame kept its later 2D and sprites */
static int stage_ran;
static int first_fits;
static int spare_fits;
static int later_kept;
/* render_fits is TRUE where step 0 found the PVR able to take the first
 * picture on time. second_short is TRUE where first_fits and render_fits are
 * and step 0 found the second half too short for step 1 and the pass.
 * bitmap_waits is TRUE where a bitmap waited for its upload as step 0 ended */
static int render_fits;
static int second_short;
static int bitmap_waits;
/* step1_start is when step 1 began, and middle the middle vsync as show_first
 * sets it. middle_wait is the counts the first picture's flip waited for the
 * TA and the bank, which present_idle gives */
static Uint32 step1_start;
static Uint32 middle;
static Uint32 middle_wait;
/* pass_end is when the pass's callbacks must end, leaving room for the tail,
 * the TA's intake and SECOND_ROOM. stopped is TRUE where the pass stopped
 * before a callback that could end past pass_end. it is TRUE too where the
 * callbacks ended past it, and the pass stopped before its tail. stopped_at is
 * when that callback would end, taking what its task's step took on step 0.
 * else it is when the pass stopped before its tail */
static Uint32 pass_end;
static int stopped;
static Uint32 stopped_at;
/* why present_second dropped the second picture, or DROP_NONE: DROP_TIME
 * where its pass stopped or its tail ended past its deadline, and DROP_HELD
 * where the camera moved over step 0 alone or a record didn't fit.
 * present_end takes a drop for time as a miss, and hands either on as
 * holding, to present_hold and to the next frame's step 0 */
enum { DROP_NONE, DROP_HELD, DROP_TIME };
static int dropped;
static int holding;
/* the store, STORE_MARKS, STORE_SHAPES or STORE_SHADOWS, that a record the
 * second picture needs didn't fit in. it is 0 where each fit. shapes_most is
 * the most shapes of a player's the pass kept or tried to */
static int lost;
static int shapes_most;
/* untimed_run is TSTR as the outermost present_untimed begin found it.
 * untimed_depth counts the begins yet to end. it is 0 but on step 1 of a
 * split frame, where present_sprite reads it */
static Uint8 untimed_run;
static int untimed_depth;
/* TRUE where present_sprite keeps njDrawSprite2D's and njDrawSprite3D's
 * sprites: from the first present_end on, except in a picture's replay */
static int sprites_kept LINKED_LAST_DATA(sprites_kept);

/* the camera's pose: camera_work, its angles and position, and the eye of the
 * view built from them. camera_add_offset's shakes move the eye */
struct pose {
    struct task_work *work;
    struct angles ang;
    NJS_POINT3 pos;
    NJS_POINT3 eye;
};
/* how the camera went from one pose to the next. WENT_ELSE is another camera
 * or none. the others are the same camera, standing or moving */
enum went { WENT_ELSE, WENT_STOOD, WENT_MOVED };
/* the pose the last frame's steps left, and the pose step 0 left */
static struct pose start_pose;
static struct pose first_pose;
/* TRUE where the last frame's camera stood over step 0 and moved over the
 * later steps */
static int moved_later;
/* the second picture's view, from the pose between the pictures' */
static NJS_VIEW between;

/* the Ninja state a kept draw keeps, with the 2D draws' anchor, cover and
 * pillarbox */
struct ninja_state {
    /* the current context's polygon header words */
    Uint32 header[4];
    Uint32 control;
    Uint32 attr_and;
    Uint32 attr_or;
    NJS_ARGB material;
    NJS_TEXLIST *texlist;
    Uint32 texture;
    Uint32 bank;
    Float anchor;
    Sint16 cover;
    Sint16 pillarbox;
};

/* a kept draw's copy of its sprite, of the frame it draws and of the depth it
 * took. a later draw may change the frame in the texture animation. the copy's
 * sprite points at the copy's frame, so a replay draws it as kept */
struct kept_sprite {
    NJS_SPRITE sprite;
    NJS_TEXANIM frame;
    Float depth;
};

/* the tables of a list's store. a table gains an entry only where its words
 * differ from its last */
enum { TABLE_STATE, TABLE_MATRIX, TABLE_SHADING, TABLES };

#ifdef DREAMCAST
/* pack(8), as for NJS_VIEW. Ninja moves a matrix on an 8-byte boundary by
 * pairs of floats, in half the moves. the views start 16 bytes in, and pack(8)
 * aligns each list to 8 */
#pragma pack(push, 8)
#endif
/* a list of draws a picture to come may replay, each an sa_draw_kept. the
 * draws fill the store from its bottom. their entries fill it from the top
 * down: the tables', and the copies of sprites and welded models. the
 * blocks present_found keeps follow them down in first_draws' store, once
 * step 0 has kept its last draw. top is the store's bytes below the
 * entries. full is TRUE where a draw didn't fit. last is each table's last
 * entry, or 0 for none. the tasks lie apart from the draws, so that
 * present_forget reads a line for each eight draws */
struct draws {
    Uint8 *store;
    struct task **task;
    int most;
    int count;
    NJS_MATRIX views[VIEWS_MOST];
    int view_count;
    int full;
    Uint32 top;
    Uint16 last[TABLES];
};
#ifdef DREAMCAST
#pragma pack(pop)
_Static_assert(__builtin_offsetof(struct draws, views) % 8 == 0 &&
                   _Alignof(struct draws) % 8 == 0,
               "a view's matrix lies off the 8-byte boundary");
#endif

/* a 2D draw kept for the other picture, with its task or null and its
 * arguments. a sprite keeps a copy of itself and its frame. words is where its
 * vertices start in flats' words. a layer's marker, of kind FLAT_LAYER, is no
 * draw. it keeps the layer's owner as its task, and its emit and value where
 * a sprite keeps its copies. count is the 2D draws that follow it, the
 * layer's span, a the layer's most, and state Ninja's draw state as the layer
 * began */
struct flat {
    struct task *task;
    enum present_kind kind;
    Int count;
    Int a;
    Float pri;
    Uint32 attr;
    union {
        struct {
            NJS_SPRITE sprite;
            NJS_TEXANIM frame;
        };
        struct {
            void (*emit)(enum present_picture picture, Uint32 value);
            Uint32 value;
        } layer;
    };
    int words;
    struct ninja_state state;
};
/* the kind of a layer's marker, past each of present_kind's */
#define FLAT_LAYER ((enum present_kind)(PRESENT_TEXT + 1))

/* a half's 2D draws, and their vertices. full is TRUE where a draw didn't
 * fit */
struct flats {
    struct flat flat[FLATS_MOST];
    int count;
    Uint32 words[FLAT_WORDS];
    int used;
    int full;
};

/* a task's marks for the second picture. present_end clears every task's marks
 * as the frame ends, and present_forget a deleted task's */
/* its step drew models or sprite_draw_3d sprites on step 1 */
#define DREW_LATER 0x1
/* the pass replays its kept draws */
#define HOLDS 0x2
/* it has kept draws */
#define HAS_HELD 0x4
/* its callback drew 2D in the pass, or its step drew an njDrawSprite2D sprite
 * on step 1 between present_untimed's begin and end */
#define DREW_FLAT 0x8
/* its step drew njDrawSprite3D sprites after step 0 */
#define SPRITES_LATER 0x10
/* its callback drew an njDrawSprite3D sprite in the pass, or its step drew
 * one on step 1 between present_untimed's begin and end */
#define DREW_SPRITE 0x20
/* its callback placed a shadow in the pass */
#define DREW_SHADOW 0x40
/* its step drew on step 0 */
#define DREW_FIRST 0x80
/* its step drew 2D after step 0 */
#define FLATS_LATER 0x100
/* its step sent more on step 0 than njDrawSprite3D sprites, less what the
 * steps it ran sent */
#define DREW_OTHER 0x200
/* above SPENT_SHIFT, a DREW_FIRST task keeps the counts its step took on step
 * 0. those exclude the steps it ran. the pass takes them as what its callback
 * needs */
#define SPENT_SHIFT 10
static struct {
    struct task *task;
    Uint32 marks;
} marks[MARKS_SLOTS];
static int marks_used;

/* first_held keeps step 0's draws for the second picture. they are its
 * njDrawSprite3D sprites, and the draws of a task callback_draws refuses.
 * the room they leave keeps the blocks the later steps name by
 * present_found. later_held keeps the njDrawSprite3D sprites after step 0
 * for the next first picture */
static Uint8 first_held[FIRST_MOST * HELD_BYTES]
    __attribute__((aligned(HELD_LINE)));
static Uint8 later_held[LATER_MOST * HELD_BYTES]
    __attribute__((aligned(HELD_LINE)));
static struct task *first_tasks[FIRST_MOST];
static struct task *later_tasks[LATER_MOST];
/* each by position: the native slice's float pass, tools/floats.py, reads
 * no designator */
static struct draws first_draws = {
    first_held, first_tasks, FIRST_MOST, 0, {{0}}, 0, 0, sizeof(first_held)};
static struct draws later_draws = {
    later_held, later_tasks, LATER_MOST, 0, {{0}}, 0, 0, sizeof(later_held)};
/* the models step 0's welds wrote, as present_welded names them. they lie in
 * an entry of first_held taken for the first model, and welded is null until
 * then. a pointer is a word on the Dreamcast, so WELDED_MOST models and the
 * count fill HELD_BYTES. a kept draw of one keeps a copy of the model, its
 * points and normals in another entry. they take the store's room, since the
 * image's .bss lies under the module area */
#define WELDED_MOST ((int)(HELD_BYTES / sizeof(Uint32)) - 1)
struct welded {
    int count;
    const NJS_MODEL *model[WELDED_MOST];
};
static struct welded *welded;
/* step 0's 2D, for the second picture, and the 2D after step 0, for the next
 * frame's first */
static struct flats first_flats;
static struct flats later_flats;
/* the draw and redraw present_hud was last called with, which hud_emit
 * calls. the stage loops call present_hud once a frame, after the frame's
 * first picture, so the next first picture finds the pair of the call that
 * kept its marker */
static struct {
    void (*redraw)(void (*draw)(void));
    void (*draw)(void);
} hud;
/* a shadow step 1 of a split frame placed, and the task whose step placed
 * it, or null */
struct kept_shadow {
    struct shadow_place place;
    struct task *task;
};
/* the shadows step 1 placed, which the pass draws except for a task whose
 * callback drew one */
static struct kept_shadow shadows[SHADOWS_MOST];
static int shadows_count;

#ifdef DREAMCAST
/* pack(8), as for struct draws: it aligns saved and its two matrices to 8 */
#pragma pack(push, 8)
#endif
/* Ninja's draw state, which a picture the shipped frame doesn't draw saves and
 * puts back */
static struct {
    KMVERTEXCONTEXT contexts[NJD_CONTEXT_MAX];
    Uint32 color_modes[NJD_CONTEXT_MAX];
    KMVERTEXCONTEXT *context;
    Uint32 *color_mode;
    NJS_VIEW *view;
    NJS_MATRIX view_matrix;
    NJS_MATRIX matrix;
    NJS_MATRIX *matrix_ptr;
    Sint32 stack_size;
    struct ninja_state state;
    struct draw_shading shading;
    Float depth;
    NJS_VECTOR easy_light;
} saved;
#ifdef DREAMCAST
#pragma pack(pop)
_Static_assert(__builtin_offsetof(__typeof__(saved), view_matrix) % 8 == 0 &&
                   __builtin_offsetof(__typeof__(saved), matrix) % 8 == 0 &&
                   _Alignof(__typeof__(saved)) % 8 == 0,
               "a saved matrix lies off the 8-byte boundary");
#endif

/* copy words 32-bit words from from to to, two records that don't overlap.
 * -Os calls the runtime's memcpy for a struct of 16 bytes or more. words_copy
 * fails the compile where either pointer names a type GCC aligns to less than
 * a word, as an NJS_TEXANIM's Sint16s or an NJS_BGRA's bytes: a 32-bit load
 * or store off a 4-byte boundary is an address error. on the Dreamcast,
 * SH4ZAM's shz_memcpy4 copies the words by MOV.L alone, eight at a time and
 * then one at a time */
#define WORD_ALIGNED(pointer)                                                  \
    _Static_assert(_Alignof(__typeof__(*(pointer))) >= sizeof(Uint32),         \
                   "words_copy takes pointers to word-aligned types")
#define words_copy(to, from, words)                                            \
    do {                                                                       \
        WORD_ALIGNED(to);                                                      \
        WORD_ALIGNED(from);                                                    \
        words_copy_words(to, from, words);                                     \
    } while (0)
static inline __attribute__((always_inline)) void
words_copy_words(void *to, const void *from, int words)
{
#ifdef DREAMCAST
    shz_memcpy4(to, from, (size_t)words * sizeof(Uint32));
#else
    Uint32 *x = to;
    const Uint32 *y = from;
    int i;

#pragma GCC unroll 16
    for (i = 0; i < words; i++) {
        x[i] = y[i];
    }
#endif
}

/* copy halves 16-bit words from from to to, two records that don't overlap.
 * an NJS_TEXANIM is Sint16s alone, so the game's can lie 2 bytes off a 32-bit
 * boundary, where words_copy's loads are address errors: the Egg Hornet's
 * glow's frames lie so. on the Dreamcast, SH4ZAM's shz_memcpy2 copies the
 * halves by MOV.W alone */
static inline __attribute__((always_inline)) void
halves_copy(void *to, const void *from, int halves)
{
#ifdef DREAMCAST
    shz_memcpy2(to, from, (size_t)halves * sizeof(Uint16));
#else
    Uint16 *x = to;
    const Uint16 *y = from;
    int i;

#pragma GCC unroll 16
    for (i = 0; i < halves; i++) {
        x[i] = y[i];
    }
#endif
}

/* copy the matrix from to to, two matrices that don't overlap. each lies on
 * 8: Ninja's view matrix and the matrix stack lie on 32, saved's and the
 * lists' views are asserted on 8, and the locals are aligned to 8. on the
 * Dreamcast, SH4ZAM's shz_mat4x4_copy moves it by pairs of floats. a build
 * without NDEBUG traps on a matrix off 8 */
static inline __attribute__((always_inline)) void
matrix_copy(NJS_MATRIX *to, const NJS_MATRIX *from)
{
#ifdef DREAMCAST
    assert(((uintptr_t)to | (uintptr_t)from) % 8 == 0);
    shz_mat4x4_copy((shz_mat4x4_t *)to, (const shz_mat4x4_t *)from);
#else
    memcpy(*to, *from, sizeof(NJS_MATRIX));
#endif
}

static void state_get(struct ninja_state *state)
{
    const KMVERTEXCONTEXT *context = _nj_current_ctx_;

    state->header[0] = context->GLOBALPARAMBUFFER;
    state->header[1] = context->ISPPARAMBUFFER;
    state->header[2] = context->TSPPARAMBUFFER;
    state->header[3] = context->TexturePARAMBUFFER;
    state->control = _nj_control_3d_flag_;
    state->attr_and = _nj_constant_attr_and_;
    state->attr_or = _nj_constant_attr_or_;
    words_copy(&state->material, &_nj_constant_material_,
               sizeof(NJS_ARGB) / sizeof(Uint32));
    state->texlist = _nj_current_texlist;
    state->texture = _nj_current_texture;
    state->bank = _nj_current_texture_bank;
    state->anchor = port_wide_anchor;
    state->cover = port_wide_cover;
    state->pillarbox = port_pillarbox;
}

static void state_put(const struct ninja_state *state)
{
    KMVERTEXCONTEXT *context = _nj_current_ctx_;

    context->GLOBALPARAMBUFFER = state->header[0];
    context->ISPPARAMBUFFER = state->header[1];
    context->TSPPARAMBUFFER = state->header[2];
    context->TexturePARAMBUFFER = state->header[3];
    _nj_control_3d_flag_ = state->control;
    _nj_constant_attr_and_ = state->attr_and;
    _nj_constant_attr_or_ = state->attr_or;
    words_copy(&_nj_constant_material_, &state->material,
               sizeof(NJS_ARGB) / sizeof(Uint32));
    _nj_current_texlist = state->texlist;
    _nj_current_texture = state->texture;
    _nj_current_texture_bank = state->bank;
    port_wide_anchor = state->anchor;
    port_wide_cover = state->cover;
    port_pillarbox = state->pillarbox;
}

static void ninja_save(void)
{
    memcpy(saved.contexts, _nj_context_, sizeof(saved.contexts));
    memcpy(saved.color_modes, _nj_ctx_color_mode_, sizeof(saved.color_modes));
    saved.context = _nj_current_ctx_;
    saved.color_mode = _nj_color_mode_;
    saved.view = _nj_view_;
    matrix_copy(&saved.view_matrix, &_nj_view_matrix_);
    njGetMatrix(&saved.matrix);
    saved.matrix_ptr = _nj_current_matrix_ptr_;
    saved.stack_size = _stack_size_;
    state_get(&saved.state);
    draw_get_shading(&saved.shading);
    saved.depth = sprite_get_depth();
    saved.easy_light = *port_easy_light();
}

static void ninja_restore(void)
{
    memcpy(_nj_context_, saved.contexts, sizeof(saved.contexts));
    memcpy(_nj_ctx_color_mode_, saved.color_modes, sizeof(saved.color_modes));
    _nj_current_ctx_ = saved.context;
    _nj_color_mode_ = saved.color_mode;
    _nj_view_ = saved.view;
    matrix_copy(&_nj_view_matrix_, &saved.view_matrix);
    _nj_current_matrix_ptr_ = saved.matrix_ptr;
    _stack_size_ = saved.stack_size;
    njSetMatrix(NULL, &saved.matrix);
    state_put(&saved.state);
    draw_put_shading(&saved.shading);
    sprite_set_depth(saved.depth);
    *port_easy_light() = saved.easy_light;
}

/* stop timer 1, and return TSTR as it was, which the caller writes back. the
 * port's own work stops it, so SEGA's extra step times the steps as at 30
 * fps */
static Uint8 timer_stop(void)
{
    Uint8 run = TSTR;

    TSTR = run & ~STR1;
    return run;
}

/* task's first slot in marks: the top MARKS_BITS bits of a multiplicative
 * hash of its address */
static Uint32 marks_slot(const struct task *task)
{
    return ((Uint32)task >> 4) * 2654435761U >> (32 - MARKS_BITS);
}

/* task's marks, or null where it has none */
static Uint32 *marks_find(const struct task *task)
{
    Uint32 i = marks_slot(task);

    for (;; i = (i + 1) & (MARKS_SLOTS - 1)) {
        if (marks[i].task == task) {
            return &marks[i].marks;
        }
        if (marks[i].task == NULL) {
            return NULL;
        }
    }
}

/* mark task with mark, and return its marks. past MARKS_MOST tasks it marks
 * nothing, the second picture is lost, and it returns null */
static Uint32 *marks_add(struct task *task, Uint32 mark)
{
    Uint32 i = marks_slot(task);

    for (;; i = (i + 1) & (MARKS_SLOTS - 1)) {
        if (marks[i].task == task) {
            marks[i].marks |= mark;
            return &marks[i].marks;
        }
        if (marks[i].task == NULL) {
            break;
        }
    }
    if (marks_used >= MARKS_MOST) {
        lost = STORE_MARKS;
        return NULL;
    }
    marks_used++;
    marks[i].task = task;
    marks[i].marks = mark;
    return &marks[i].marks;
}

_Static_assert(__builtin_offsetof(struct task_work, pos) ==
                       __builtin_offsetof(struct task_work, ang) +
                           3 * sizeof(Uint32) &&
                   __builtin_offsetof(struct task_work, scl) ==
                       __builtin_offsetof(struct task_work, ang) +
                           6 * sizeof(Uint32) &&
                   sizeof(struct angles) + 2 * sizeof(NJS_POINT3) ==
                       POSE_WORDS * sizeof(Uint32) &&
                   __builtin_offsetof(struct task_work, collision) >=
                       __builtin_offsetof(struct task_work, ang) +
                           POSE_WORDS * sizeof(Uint32),
               "a work's pose is nine words from ang, short of its collision");

/* a step's watch of its task's work, on the stack of step_first or step_taken.
 * outer is the watch of the step that runs this one. task is null once the
 * step has deleted it. work is the task's work as the step began, and found
 * that work as the step found it. a draw that finds the task with another
 * work, or none, sets drew to -1, and a step that ends so arms, names and
 * keeps nothing. drew is step 0's: 0 until the step makes one of
 * present_record's draws or places a shadow, then 1 while each one watched
 * found the pose as the step did, and -1 once one found it moved. early is
 * step 0's too: the fields a watched draw found changed, a set of FIELD_.
 * strict is TRUE for a candidate, whose every such draw and shadow the watch
 * sees. of any other task it sees the first alone, since present_record sends
 * none of first_task's later models to keep_step. a draw another task's step
 * makes for the task by name, inside the watched step, sets drew to -1 too. so
 * does the step's own call of present_plain.
 *
 * block is the block the step named by present_read, words long, and kept
 * the copy in reads of the block as the step's first call found it. read
 * is 0 until that call and 1 from it. it is 2 once one of those draws or
 * shadows has found the block as kept has it. it is -1 once one of them or
 * a later call found the block changed, or the block was refused, and
 * where drew is set to -1 for a draw by name or for present_plain. base is
 * reads_used as the watch began, which step_first puts back. slot is the
 * task's slot on a later step, and null on step 0 */
struct watch {
    struct watch *outer;
    struct task *task;
    struct task_work *work;
    struct task_work found;
    Uint32 early;
    Uint32 *block;
    Uint32 *kept;
    struct rewind *slot;
    int base;
    Uint16 words;
    Sint8 drew;
    Sint8 strict;
    Sint8 read;
};
/* the watch of the step running, or null */
static struct watch *watching;

/* a step step_measured runs, on its stack. outer is the measure of the step
 * that runs it, or measured for the outermost. task is the task it measures,
 * and null once present_forget forgets that task: a task made at its address
 * in the step takes neither its mark nor its counts. sent is what the
 * present_run steps nested in the step have sent, sprites what of it their
 * njDrawSprite3D sprites sent, and spent the counts they took. as the step
 * ends, step_measured adds to its outer measure's what the step sent and took,
 * the nested steps' among them */
struct measure {
    struct measure *outer;
    struct task *task;
    Uint32 sent;
    Uint32 sprites;
    Uint32 spent;
};
/* the measure of the step running, or measured where none runs. measured
 * names no task, and its sums run on unread */
static struct measure measured;
static struct measure *measuring = &measured;
/* the candidates, a bit for each value marks_slot hashes a task to: a task
 * whose step, on step 0 of the last frame that kept records, drew its work
 * as it found it and then changed a field step_first would arm it for, or
 * drew the block it named by present_read as its first call found it and
 * then changed the block. each such step names its task in named, and
 * present_end makes named the candidates as the frame ends. only a
 * candidate is armed: for the fields of its work once each of
 * present_record's draws and each shadow of its step found the pose
 * unmoved, and for its block whatever its step did to its pose. so a step
 * that draws, moves and draws again is never armed for its pose: its
 * second draw shows the moved pose in the first picture already. a step
 * that draws, counts and draws again is armed for its pose alone, where it
 * moves that after both draws. a task that starts to move or count is a
 * candidate a frame before it is armed. two tasks may share a bit, and a
 * task may take the bit of one deleted at its address. the watch then sees
 * every draw of a task that isn't moving, and step_measured prices its
 * callback at nothing where those draws send nothing, as marks_first says.
 * such a task is armed in the frame it starts to move, a frame sooner */
static Uint32 candidates[MARKS_SLOTS / 32];
static Uint32 named[MARKS_SLOTS / 32];

/* a task whose callback the pass gives what its last step found.
 * REWIND_ARMED: on step 0 its step drew its work, then changed the fields of
 * late. left is the pose as that step left it, and found is yet to be taken.
 * REWIND_TAKEN: found is the work as its step of taken, the frame's last so
 * far, found it. REWIND_VOID: its callback finds the frame's last work. it
 * was deleted, ran its step twice in a later step or was armed by two runs on
 * step 0, changed its step or its mode, took a child, moved a player by hand,
 * was drawn by name after its own step on step 0, called present_plain, is a
 * child that another task's step placed between its own steps, or was armed
 * for no pose and found another submode on a later step than step 0's step
 * found, or was armed for its block alone and a later step's present_read
 * took FIELD_BLOCK out of late.
 *
 * late is a set of FIELD_: the fields step 0's step changed after its
 * draws. each draw of that step found each of them as the step did. where
 * one of those draws found any field changed, late holds no field of the
 * wider set. the pass gives the pose where late holds it, and the wider
 * set where late holds any of it and rewind_give's tests pass. late holds
 * FIELD_BLOCK where step 0's step named a block by present_read, drew it
 * as that call found it and then changed it. a later step's present_read
 * that names another block or length, or a block it can't keep, finds no
 * room for this one, or finds it changed since that step's first call,
 * takes FIELD_BLOCK out */
enum { REWIND_NONE, REWIND_ARMED, REWIND_TAKEN, REWIND_VOID };
struct rewind {
    /* the step step 0 ran, and the work's mode and submode as it found
     * them */
    void (*step)(struct task *task);
    Sint8 mode;
    Sint8 submode;
    Uint8 state;
    Uint8 taken;
    Uint32 late;
    struct task_work found;
    /* the pose as the task's last step left it */
    Uint32 left[POSE_WORDS];
    /* the block step 0's step named, words long. kept is null until a later
     * step's present_read keeps the block in reads, as that call found it,
     * and block_step is the last step that did. given is TRUE once the
     * pass's callback has taken those bytes into block. kept then holds the
     * frame's last, which go back as the call of the callback that took them
     * ends. the slot gives its block once a pass */
    Uint32 *block;
    Uint32 *kept;
    Uint16 words;
    Uint8 block_step;
    Uint8 given;
};
/* each slot's task, or null, apart from the slots: a look for a task's slot
 * reads these words alone, and a frame's end clears no more than them */
static struct task *rewind_tasks[REWIND_SLOTS];
static struct rewind rewinds[REWIND_SLOTS];
static int rewinds_used;
/* TRUE where a task rewind_arm would arm found no slot left for it this
 * frame, or an armed task's block found no room in reads. present_figures
 * then gives the slots as full */
static int rewinds_full;
/* a bit for each value marks_slot hashes an armed task to. a later step
 * looks for the slot of a task only where its bit is set */
static Uint32 armed[MARKS_SLOTS / 32];
/* TRUE on the later steps of a split frame whose step 0 armed a task */
static int rewinding LINKED_LAST_DATA(rewinding);
/* the task whose callback the pass calls and gave the wider set, or null.
 * rewind_draw puts back the outer callback's as each callback ends */
static const struct task *rewound LINKED_LAST_DATA(rewound);
/* the store of the blocks tasks name by present_read, and its words taken.
 * on step 0 each watch's copy lies above its outer watch's, and goes as the
 * watch ends. on a later step an armed task's copy stays to the frame's
 * end */
static Uint32 reads[READS_WORDS];
static int reads_used;
/* the slot of the task whose callback the pass is calling, where that
 * callback's present_read may take the block the slot kept, and else
 * null. read_give clears it as the callback takes the block. rewind_draw
 * puts back the outer callback's as each callback ends */
static struct rewind *giving LINKED_LAST_DATA(giving);

/* Two values follow the entry in first_held. The writer saves the
 * first before its step. founds_put saves the second before drawing
 * and puts it back afterwards. For a mesh these are both pointers.
 * The first points just past the second, to a copy of the UV list.
 * task is the writer, if any. Deleting it clears block. */
struct found {
    struct found *next;
    struct task *task;
    Uint8 *block;
    Uint32 bytes;
};
/* an entry's bytes: as the step found them, or the frame's last */
#define FOUND_BYTES(found, last)                                               \
    ((Uint8 *)((found) + 1) + ((last) ? (found)->bytes : 0))
/* the blocks named on founds_step, the last named first, or null.
 * founds_step is the step that named them, and founds_top first_draws' top
 * as that step's first block found it. present_second leaves founds null
 * where founds_step isn't the frame's last step */
static struct found *founds LINKED_LAST_DATA(founds);
static int founds_step LINKED_LAST_DATA(founds_step);
static Uint32 founds_top LINKED_LAST_DATA(founds_top);
/* the blocks present_found found no room for in the frame, which
 * present_figures gives the readout */
static Uint32 founds_lost LINKED_LAST_DATA(founds_lost);

/* a word that addresses the Dreamcast's RAM by one of the game's three views
 * of it: its top byte is 0x0c, P1's 0x8c or P2's 0xac. a host's heap lies in
 * P1's view too, where engine/tools/stubs.py places heap_arena. no angle a
 * task turns through and no place or scale it stands at has such bits for
 * long. as an angle they are 3072 to 3328 turns one way, or 21248 turns or
 * more the other. as a float they are 9.9e-32 to 3.9e-31 either side of 0,
 * or -1.8e-12 to -7.3e-12. a word of the vars may hold two 16-bit fields or
 * four bytes, and reads as an address while its top byte is one of the
 * three: a 16-bit angle in its top half reads so at 768 of its 65536
 * values. a task with such a word is given none of the wider set in a frame
 * whose last step changes the word. it names no address of a host's own
 * image, where the host's statics lie: a word that points at one is given
 * as an angle or a place is. no step frees a static */
#define RAM_TOP(word) ((word) >> 24)
#define RAM_WORD(word)                                                         \
    (RAM_TOP(word) == 0x0c || RAM_TOP(word) == 0x8c || RAM_TOP(word) == 0xac)

/* TRUE where work's pose has the bits of pose */
LINKED_LAST(pose_same)
static int pose_same(const Uint32 *pose, const struct task_work *work)
{
    const Uint32 *now = POSE(work);
    int i;

#pragma GCC unroll 16
    for (i = 0; i < POSE_WORDS; i++) {
        if (pose[i] != now[i]) {
            return FALSE;
        }
    }
    return TRUE;
}

/* the fields of work whose bits differ from found's, a set of FIELD_ */
LINKED_LAST(fields_changed)
static Uint32 fields_changed(const struct task_work *found,
                             const struct task_work *work)
{
    const Uint32 *was = VARS(found);
    const Uint32 *now = VARS(work);
    Uint32 changed = 0;
    int i;

    if (found->tick != work->tick) {
        changed |= FIELD_TICK;
    }
    if (found->timer != work->timer) {
        changed |= FIELD_TIMER;
    }
#pragma GCC unroll 8
    for (i = 0; i < VARS_WORDS; i++) {
        if (was[i] != now[i]) {
            changed |= FIELD_VARS << i;
        }
    }
    if (!pose_same(POSE(found), work)) {
        changed |= FIELD_POSE;
    }
    return changed;
}

/* TRUE where one of the words of was differs from its word of now, and
 * either of the two addresses RAM */
LINKED_LAST(ram_changed)
static int ram_changed(const Uint32 *was, const Uint32 *now, int words)
{
    int i;

    for (i = 0; i < words; i++) {
        if (was[i] != now[i] && (RAM_WORD(was[i]) || RAM_WORD(now[i]))) {
            return TRUE;
        }
    }
    return FALSE;
}

/* TRUE where the words of was have the bits of those of now */
LINKED_LAST(words_same)
static int words_same(const Uint32 *was, const Uint32 *now, int words)
{
    int i;

    for (i = 0; i < words; i++) {
        if (was[i] != now[i]) {
            return FALSE;
        }
    }
    return TRUE;
}

/* task's slot in rewinds, or null where it has none. where most isn't 0 it
 * takes a slot for a task that has none, while fewer than most are taken.
 * where most or more are, it returns null and sets rewinds_full */
LINKED_LAST(rewind_slot)
static struct rewind *rewind_slot(const struct task *task, int most)
{
    Uint32 i = ((Uint32)task >> 4) * 2654435761U >> (32 - REWIND_BITS);

    for (;; i = (i + 1) & (REWIND_SLOTS - 1)) {
        if (rewind_tasks[i] == task) {
            return &rewinds[i];
        }
        if (rewind_tasks[i] == NULL) {
            break;
        }
    }
    if (most == 0) {
        return NULL;
    }
    if (rewinds_used >= most) {
        rewinds_full = TRUE;
        return NULL;
    }
    rewinds_used++;
    rewind_tasks[i] = (struct task *)task;
    rewinds[i].state = REWIND_NONE;
    return &rewinds[i];
}

/* make task's slot void for the frame's rest, where it has one */
LINKED_LAST(rewind_void)
static void rewind_void(const struct task *task)
{
    struct rewind *slot;

    if (rewinds_used != 0) {
        slot = rewind_slot(task, 0);
        if (slot != NULL) {
            slot->state = REWIND_VOID;
        }
    }
}

/* marks_first's and present_shadow's call on step 0, where a watch runs:
 * task made one of present_record's draws or placed a shadow. where the
 * watch is task's own, it keeps whether the pose stood as the step found
 * it, and which fields didn't. a block the step named by present_read is
 * watched beside the pose, by a verdict of its own: the draw must find it
 * as the step's first call did. it returns TRUE where the watch must see
 * the task's next draw too: the task is a candidate, and each draw so far
 * found the pose unmoved or the block unchanged.
 *
 * where the watch is another task's, the draw is one made for task inside
 * that task's step: by name, as port.h's present_run says, or by a step of
 * task's own that takes no watch. it shows the work task has now, which
 * its own step may have changed, and the first picture has it. so each
 * outer watch of task takes a moved draw and a changed block, and a slot
 * task took is void. a draw by name made where no watch runs comes to no
 * call of this. step_first voids the slot of an armed task that is run by
 * name. so only a draw by name of a task whose own step is still to run on
 * step 0 counts against no task, and that step's watch sees the work such
 * a draw showed. it stays out of line, in the last code, so that
 * marks_first and present_shadow keep their places in
 * config/1st_read/order.txt */
LINKED_LAST(watch_drew)
static int watch_drew(const struct task *task) __attribute__((noinline));
static int watch_drew(const struct task *task)
{
    struct watch *watch = watching;
    Uint32 changed;

    if (watch->task != task) {
        for (watch = watch->outer; watch != NULL; watch = watch->outer) {
            if (watch->task == task) {
                watch->drew = -1;
                watch->read = -1;
            }
        }
        rewind_void(task);
        return FALSE;
    }
    if (watch->read > 0) {
        watch->read =
            words_same(watch->kept, watch->block, watch->words) ? 2 : -1;
    }
    /* a draw of another work than the step began with says nothing of the
     * one it found */
    if (task->work != watch->work) {
        watch->drew = -1;
    }
    if (watch->drew < 0 || (watch->drew > 0 && !watch->strict)) {
        return watch->strict && watch->read > 0;
    }
    changed = fields_changed(&watch->found, task->work);
    watch->early |= changed;
    watch->drew = (changed & FIELD_POSE) ? -1 : 1;
    return watch->strict && (watch->drew > 0 || watch->read > 0);
}

/* present_forget's call: no measure or watch names task again, and its slot
 * is void for the frame's rest. so a task made at its address takes no mark
 * from the step that measured task, and its callback finds the frame's last
 * work. the pass leaves each block that task's step named as the frame left
 * it, since the task's destructor may free one. it stays out of line, in the
 * last code, so that present_forget keeps its place in
 * config/1st_read/order.txt */
LINKED_LAST(rewind_forget)
static void rewind_forget(const struct task *task) __attribute__((noinline));
static void rewind_forget(const struct task *task)
{
    struct measure *measure;
    struct watch *watch;
    struct found *found;

    for (measure = measuring; measure != NULL; measure = measure->outer) {
        if (measure->task == task) {
            measure->task = NULL;
        }
    }
    for (watch = watching; watch != NULL; watch = watch->outer) {
        if (watch->task == task) {
            watch->task = NULL;
        }
    }
    rewind_void(task);
    for (found = founds; found != NULL; found = found->next) {
        if (found->task == task) {
            found->block = NULL;
        }
    }
}

/* the last task keep_step marked DREW_FIRST, and its marks. first_task is null
 * outside step 0 of a frame that keeps records, and once its task is
 * deleted. it is null too once a candidate's draw found its pose unmoved, so
 * that present_record sends the candidate's next model to keep_step, where
 * its watch sees it */
Int present_record_models;
static struct task *first_task;
static Uint32 *first_mark;

/* TRUE where the pass draws task by its callback: it has one, and it isn't
 * its step. else the pass replays the draws its step made on step 0. it
 * stays in line: present_record's test of it runs at each model a step
 * draws, and a call would cost that test a save of its registers */
static inline __attribute__((always_inline)) int
callback_draws(const struct task *task)
{
    return task->draw != NULL && task->draw != task->step;
}

static inline void sync_record_models(void)
{
    present_record_models = !frame_redrawing && keeping != KEEP_NONE;
}

/* mark task DREW_FIRST for a draw its step made on step 0, and make it
 * first_task. it stays out of line, so that keep_step keeps the present kernel
 * in its window in config/1st_read/kernel.txt */
static void marks_first(struct task *task) __attribute__((noinline));
static void marks_first(struct task *task)
{
    first_mark = marks_add(task, DREW_FIRST);
    first_task = task;
    /* a candidate's next model comes back here: with no first_task,
     * present_record sends it to keep_step. step_measured then finds no
     * first_task for a task that made such a draw and sent nothing of its
     * own, and adds no counts to its marks: the pass takes its callback to
     * need none. the test of watching stays here, so that a draw no watch
     * runs over never enters the last code */
    if (watching != NULL && watch_drew(task)) {
        first_task = NULL;
    }
}

/* TRUE where matrices a and b have the same bits. it compares words, where
 * the runtime's memcmp compares bytes */
static int matrix_same(const Float *a, const Float *b)
{
    const Uint32 *x = (const Uint32 *)a;
    const Uint32 *y = (const Uint32 *)b;
    Uint32 i;

    for (i = 0; i < sizeof(NJS_MATRIX) / sizeof(Uint32); i++) {
        if (x[i] != y[i]) {
            return FALSE;
        }
    }
    return TRUE;
}

/* the index in list's views of Ninja's view matrix, which it adds where new.
 * it returns -1 where the views are full */
static int view_index(struct draws *list)
{
    int i;

    for (i = list->view_count - 1; i >= 0; i--) {
        if (matrix_same(list->views[i], _nj_view_matrix_)) {
            return i;
        }
    }
    if (list->view_count >= VIEWS_MOST) {
        return -1;
    }
    matrix_copy(&list->views[list->view_count], &_nj_view_matrix_);
    return list->view_count++;
}

/* list's store's entry at index */
#define HELD_ENTRY(list, index) ((void *)((list)->store + (index) * HELD_UNIT))

/* where the line of list's store that its next draw takes ends. a draw takes
 * a unit, and two fill a line */
static inline __attribute__((always_inline)) Uint32
draws_reach(const struct draws *list)
{
    return ((list->count + 2) & ~1) * HELD_UNIT;
}

/* empty list's store and views */
static void draws_clear(struct draws *list)
{
    list->count = list->view_count = list->full = 0;
    list->top = list->most * HELD_BYTES;
    list->last[TABLE_STATE] = list->last[TABLE_MATRIX] =
        list->last[TABLE_SHADING] = 0;
}

/* take bytes from the top of list's store, rounded to whole units. it returns
 * null where they would reach the line the next draw takes. it tests bytes
 * against the room between that line and top before it rounds them, so no
 * sum wraps: a top under that line has no room, and bytes past the room fit
 * whatever their rounding. a replay reads only words a keep wrote there, and
 * founds_put only bytes saved for the pass, so MOVCA.L may claim each
 * whole line unread */
#ifdef DREAMCAST
#ifndef PRESENT_CLAIM_LINE
#define PRESENT_CLAIM_LINE(addr) shz_dcache_alloc_line(addr)
#endif
#endif

static void *store_take(struct draws *list, Uint32 bytes)
{
    Uint32 reach = draws_reach(list);
    Uint32 size;
#ifdef PRESENT_CLAIM_LINE
    Uint32 line;
#endif

    if (list->top < reach || bytes > list->top - reach) {
        return NULL;
    }
    size = (bytes + HELD_UNIT - 1) & ~(HELD_UNIT - 1);
    if (size > list->top - reach) {
        return NULL;
    }
#ifdef PRESENT_CLAIM_LINE
    for (line = (list->top - size + HELD_LINE - 1) & ~(HELD_LINE - 1);
         line + HELD_LINE <= list->top; line += HELD_LINE) {
        PRESENT_CLAIM_LINE(list->store + line);
    }
#endif
    list->top -= size;
    return list->store + list->top;
}

/* the index of an entry of list's table that holds words, which is bytes long.
 * it is the table's last entry where that holds them already, and else a new
 * one. it is 0 where no new one fits. it compares from the end where backward
 * is TRUE. two matrices that rotate alike differ first in their translations,
 * which lie at the end */
static inline __attribute__((always_inline)) Uint16
table_entry(struct draws *list, int table, const void *words, Uint32 bytes,
            int backward)
{
    const Uint32 *x = words;
    const Uint32 *y = HELD_ENTRY(list, list->last[table]);
    Uint32 n = bytes / sizeof(Uint32);
    void *entry;
    Uint32 i;

    if (list->last[table] != 0) {
        for (i = 0; i < n; i++) {
            if (x[backward ? n - 1 - i : i] != y[backward ? n - 1 - i : i]) {
                break;
            }
        }
        if (i == n) {
            return list->last[table];
        }
    }
    entry = store_take(list, bytes);
    if (entry == NULL) {
        return 0;
    }
    words_copy((Uint32 *)entry, (const Uint32 *)words, bytes / sizeof(Uint32));
    list->last[table] = list->top / HELD_UNIT;
    return list->last[table];
}

/* it returns model where step 0's welds didn't write it. else it returns a
 * copy in list's store, with the model's points and normals. it returns null
 * where the copy doesn't fit. a model with more points than the largest
 * store's bytes, or fewer than none, fits none, and the test of it keeps the
 * copy's size from wrapping */
static const NJS_MODEL *welded_copy(struct draws *list, const NJS_MODEL *model)
    __attribute__((noinline));
static const NJS_MODEL *welded_copy(struct draws *list, const NJS_MODEL *model)
{
    Uint32 points;
    NJS_MODEL *copy;
    int i;

    for (i = 0; i < welded->count && welded->model[i] != model; i++) {
    }
    if (i == welded->count) {
        return model;
    }
    if ((Uint32)model->nbPoint > sizeof(first_held)) {
        return NULL;
    }
    points = model->nbPoint * sizeof(NJS_POINT3);
    copy = store_take(list, sizeof(NJS_MODEL) +
                                points * (model->normals != NULL ? 2 : 1));
    if (copy == NULL) {
        return NULL;
    }
    words_copy(copy, model, sizeof(NJS_MODEL) / sizeof(Uint32));
    copy->points = (NJS_POINT3 *)(copy + 1);
    memcpy(copy->points, model->points, points);
    if (model->normals != NULL) {
        copy->normals = (NJS_VECTOR *)((Uint8 *)copy->points + points);
        memcpy(copy->normals, model->normals, points);
    }
    return copy;
}

/* keep in list a draw of present_task's step as an sa_draw_kept. its state,
 * matrix and shading are entries of list's tables. a sprite keeps a copy of
 * itself and its frame. a model step 0's welds wrote keeps a copy of the
 * model. it stays out of line, as marks_first does */
static void keep_draw(struct draws *list, enum present_kind kind,
                      const void *what, Int entry, Uint32 attr)
    __attribute__((noinline));
static void keep_draw(struct draws *list, enum present_kind kind,
                      const void *what, Int entry, Uint32 attr)
{
    const NJS_SPRITE *sprite = what;
    struct ninja_state state;
    NJS_MATRIX matrix;
    struct draw_shading shading;
    struct kept_sprite *copy;
    sa_draw_kept keep;
    int view;

    if (list->count >= list->most || list->top < draws_reach(list) ||
        (view = view_index(list)) < 0 ||
        (kind == PRESENT_MODEL && welded != NULL &&
         (what = welded_copy(list, what)) == NULL)) {
        list->full = TRUE;
        return;
    }
    keep.kind = kind;
    keep.view = view;
    keep.attr = attr;
    keep.shade = 0;
    state_get(&state);
    if (kind == PRESENT_MODEL) {
        /* draw_tree, draw_action, draw_motion and draw_shape_motion draw their
         * models in one run from njGetkmPointer to njSetkmPointer.
         * njSetkmPointer writes the run's header back to the context as the
         * run ends. inside such a run, the context's header lags the texture
         * set_header made current. a model kept there so keeps no current
         * texture, and its replay sets each texture its materials name */
        state.texture = NO_CURRENT_TEXTURE;
        draw_get_shading(&shading);
        keep.shade =
            table_entry(list, TABLE_SHADING, &shading, sizeof(shading), FALSE);
        keep.geometry = (Uint32)what;
    } else {
        copy = store_take(list, sizeof(struct kept_sprite));
        if (copy == NULL) {
            list->full = TRUE;
            return;
        }
        words_copy(&copy->sprite, sprite, sizeof(NJS_SPRITE) / sizeof(Uint32));
        halves_copy(&copy->frame, &sprite->tanim[entry],
                    sizeof(NJS_TEXANIM) / sizeof(Uint16));
        copy->sprite.tanim = &copy->frame;
        copy->depth = sprite_get_depth();
        keep.geometry = list->top / HELD_UNIT;
    }
    njGetMatrix(&matrix);
    keep.state = table_entry(list, TABLE_STATE, &state, sizeof(state), FALSE);
    keep.matrix =
        table_entry(list, TABLE_MATRIX, matrix, sizeof(NJS_MATRIX), TRUE);
    if (keep.state == 0 || keep.matrix == 0 ||
        (kind == PRESENT_MODEL && keep.shade == 0)) {
        list->full = TRUE;
        return;
    }
#ifdef PRESENT_CLAIM_LINE
    /* a draw at an even index starts a line, and the draw to come takes its
     * other half. MOVCA.L may so claim the line unread */
    if ((list->count & 1) == 0) {
        PRESENT_CLAIM_LINE(list->store + list->count * HELD_UNIT);
    }
#endif
    words_copy((sa_draw_kept *)list->store + list->count, &keep,
               sizeof(keep) / sizeof(Uint32));
    list->task[list->count++] = present_task;
}

/* the words a 2D draw's vertices take */
static int flat_words(enum present_kind kind, Int count, Uint32 attr)
{
    switch (kind) {
    case PRESENT_POLYGON_2D:
        /* two words for a point, one for its color, and with a texture one for
         * its uv */
        return count * (attr & NJD_USE_TEXTURE ? 4 : 3);
    case PRESENT_TEXTURE:
    case PRESENT_TEXTURE_MEMLIST:
        return count * (int)(sizeof(NJS_TEXTURE_VTX) / sizeof(Uint32));
    case PRESENT_POLYGON:
        return count * (int)(sizeof(NJS_POLYGON_VTX) / sizeof(Uint32));
    case PRESENT_TEXT:
        return count * (int)(sizeof(struct text_cell) / sizeof(Uint32));
    default:
        return 0;
    }
}

/* keep a 2D draw in flats with a copy of its vertices or cells. a sprite keeps
 * a copy of itself and the frame it draws, which may change before the
 * replay. flats is full where the draw doesn't fit. a count past FLAT_WORDS,
 * or under 0, fits no kind's draw, since a vertex or a cell takes a word or
 * more, and a sprite's count is 0. its test comes first, so the words of the
 * counts it lets past lie far from int's end. it stays out of line, as
 * marks_first does */
static void keep_flat(struct flats *flats, enum present_kind kind,
                      const void *what, Int count, Int a, Float pri,
                      Uint32 attr) __attribute__((noinline));
static void keep_flat(struct flats *flats, enum present_kind kind,
                      const void *what, Int count, Int a, Float pri,
                      Uint32 attr)
{
    struct flat *keep;
    Uint32 *to;
    int words;

    if (flats->count >= FLATS_MOST || (Uint32)count > FLAT_WORDS ||
        (words = flat_words(kind, count, attr)) > FLAT_WORDS - flats->used) {
        flats->full = TRUE;
        return;
    }
    keep = &flats->flat[flats->count++];
    keep->task = present_task;
    keep->kind = kind;
    keep->count = count;
    keep->a = a;
    keep->pri = pri;
    keep->attr = attr;
    keep->words = flats->used;
    to = &flats->words[flats->used];
    flats->used += words;
    if (kind == PRESENT_POLYGON_2D) {
        const NJS_POINT2COL *p = what;

        memcpy(to, p->p, count * sizeof(NJS_POINT2));
        memcpy(to + count * 2, p->col, count * sizeof(NJS_COLOR));
        if (attr & NJD_USE_TEXTURE) {
            memcpy(to + count * 3, p->tex, count * sizeof(NJS_COLOR));
        }
    } else if (kind == PRESENT_SPRITE_2D) {
        keep->sprite = *(const NJS_SPRITE *)what;
        keep->frame = keep->sprite.tanim[a];
    } else {
        memcpy(to, what, words * sizeof(Uint32));
    }
    state_get(&keep->state);
}

/* keep present_record's draw for a picture to come, and mark its task */
static void keep_record(enum present_kind kind, const void *what, Int count,
                        Int a, Float pri, Uint32 attr)
{
    struct task *task = present_task;

    if (keeping == KEEP_FIRST && frame_step == 0 && task != NULL) {
        marks_first(task);
    }
    if (kind >= PRESENT_POLYGON_2D) {
        keep_flat(keeping == KEEP_FIRST ? &first_flats : &later_flats, kind,
                  what, count, a, pri, attr);
        /* 2D draws on every step in the shipped game too. the shipped picture
         * shows a later step's 2D beside step 0's. the next frame's first
         * picture replays this draw. in the pass, the task's callback then
         * draws no 2D */
        if (keeping == KEEP_LATER && frame_split && task != NULL) {
            marks_add(task, FLATS_LATER);
        }
    } else if (task == NULL && kind != PRESENT_NJ_SPRITE) {
        return;
    } else if (keeping == KEEP_FIRST) {
        /* the second picture may replay each of step 0's njDrawSprite3D
         * sprites, those no task's step drew among them. it may replay a
         * task's other draws where callback_draws is FALSE for it */
        if (frame_step != 0) {
            return;
        }
        if (kind == PRESENT_NJ_SPRITE) {
            keep_draw(&first_draws, kind, what, a, attr);
        } else if (!callback_draws(task)) {
            marks_add(task, HAS_HELD);
            keep_draw(&first_draws, kind, what, a, attr);
        }
    } else if (kind == PRESENT_NJ_SPRITE) {
        /* njDrawSprite3D draws on every step in the shipped game too, beside
         * step 0's sprites. the next frame's first picture replays this
         * sprite. in the pass, the task's callback then draws no
         * njDrawSprite3D sprite. a sprite no task's step drew keeps a null
         * task, as 2D does, and marks none */
        keep_draw(&later_draws, kind, what, a, attr);
        if (frame_split && task != NULL) {
            marks_add(task, SPRITES_LATER);
        }
    } else if (frame_split && frame_step == 1) {
        marks_add(task, DREW_LATER);
    }
}

/* keep_record's call, with timer 1 stopped. it stays out of line, so that
 * present_record's frequent early returns save none of the registers it needs.
 * inlined, those saves cost 17 cycles a call */
static void keep_step(enum present_kind kind, const void *what, Int count,
                      Int a, Float pri, Uint32 attr) __attribute__((noinline));
static void keep_step(enum present_kind kind, const void *what, Int count,
                      Int a, Float pri, Uint32 attr)
{
    Uint8 run = timer_stop();

    keep_record(kind, what, count, a, pri, attr);
    TSTR = run;
}

/* mark present_task as drawing kind, 2D or an njDrawSprite3D sprite, in its
 * callback in the pass. the pass then replays none of step 0's draws of that
 * kind for it. it returns TRUE. where the task's step drew that kind after
 * step 0, it marks nothing and returns FALSE. what its steps drew stands for
 * the callback's draw then. it stays out of line, as keep_step does */
static int pass_mark(enum present_kind kind) __attribute__((noinline));
static int pass_mark(enum present_kind kind)
{
    const Uint32 *mark = marks_find(present_task);
    int sprite = kind == PRESENT_NJ_SPRITE;

    if (mark != NULL && (*mark & (sprite ? SPRITES_LATER : FLATS_LATER))) {
        return FALSE;
    }
    marks_add(present_task, sprite ? DREW_SPRITE : DREW_FLAT);
    return TRUE;
}

Int present_record(enum present_kind kind, const void *what, Int count, Int a,
                   Float pri, Uint32 attr)
{
    if (frame_redrawing) {
        return kind < PRESENT_NJ_SPRITE || present_task == NULL ||
               pass_mark(kind);
    }
    /* first_task is marked already. where the pass draws it by its callback,
     * its step's models and sprite_draw_3d sprites need no keeping. the test
     * stays here, where timer 1 runs, since keep_step's saves of its registers
     * would take longer */
    if (keeping != KEEP_NONE &&
        (present_task != first_task || present_task == NULL ||
         kind >= PRESENT_NJ_SPRITE || !callback_draws(present_task))) {
        keep_step(kind, what, count, a, pri, attr);
    }
    return TRUE;
}

/* add model to welded, the models step 0's welds wrote. where welded can't
 * take it, first_draws is full */
static void welded_add(const NJS_MODEL *model)
{
    int i;

    if (welded == NULL) {
        welded = store_take(&first_draws, sizeof(struct welded));
        if (welded == NULL) {
            first_draws.full = TRUE;
            return;
        }
        welded->count = 0;
    }
    for (i = 0; i < welded->count; i++) {
        if (welded->model[i] == model) {
            return;
        }
    }
    if (welded->count >= WELDED_MOST) {
        first_draws.full = TRUE;
        return;
    }
    welded->model[welded->count++] = model;
}

void present_welded(const struct motion *motion)
{
    const struct weld *weld = motion->welds;
    const NJS_OBJECT *base;
    Uint8 run;

    if (keeping != KEEP_FIRST || frame_step != 0 || weld == NULL) {
        return;
    }
    run = timer_stop();
    base = motion->actions[motion->wanted].action->object;
    for (; weld->base != NULL; weld++) {
        if (weld->base == base && weld->kind >= WELD_BOTH &&
            weld->kind <= WELD_TO_B) {
            welded_add(weld->object_a->model);
            welded_add(weld->object_b->model);
        }
    }
    TSTR = run;
}

LINKED_LAST(present_sprite)
Int present_sprite(enum present_kind kind, const void *what, Int count, Int a,
                   Float pri, Uint32 attr)
{
    if (!sprites_kept) {
        return TRUE;
    }
    /* a sprite a task's step draws between present_untimed's begin and end
     * is the second picture's own: untimed_depth counts only on step 1 of a
     * split frame. no first picture replays it, so nothing keeps it. it
     * stands for what its task drew of its kind on step 0, njDrawSprite3D's
     * sprites or 2D. the task's marks say that it drew that kind after step
     * 0, so its callback draws none in the pass, and that the second picture
     * has that kind of it, so the tail replays none of step 0's. they leave
     * the task's other draws to the pass. a sprite no task's step draws goes
     * to present_record as any other does. timer 1 is stopped between that
     * begin and end */
    if (untimed_depth != 0 && present_task != NULL) {
        marks_add(present_task, kind == PRESENT_NJ_SPRITE
                                    ? SPRITES_LATER | DREW_SPRITE
                                    : FLATS_LATER | DREW_FLAT);
        return TRUE;
    }
    return present_record(kind, what, count, a, pri, attr);
}

void present_untimed(int begin)
{
    if (!frame_split || frame_step != 1) {
        return;
    }
    if (begin) {
        if (untimed_depth++ == 0) {
            untimed_run = timer_stop();
        }
    } else if (--untimed_depth == 0) {
        TSTR = untimed_run;
    }
}

void present_shadow(const struct shadow_place *place)
{
    struct kept_shadow *keep;
    Uint8 run;

    if (frame_redrawing) {
        shadow_draw_placed(place);
        if (present_task != NULL) {
            marks_add(present_task, DREW_SHADOW);
        }
    } else if (frame_step == 0) {
        if (keeping == KEEP_FIRST && present_task != NULL) {
            run = timer_stop();
            marks_add(present_task, DREW_FIRST);
            /* a shadow the step places after it moves stands for step 1's
             * too, so the watch takes it as a draw. the test stays here, as
             * marks_first's does */
            if (watching != NULL) {
                watch_drew(present_task);
            }
            TSTR = run;
        }
        shadow_draw_placed(place);
    } else if (frame_split && frame_step == 1) {
        run = timer_stop();
        if (shadows_count < SHADOWS_MOST) {
            keep = &shadows[shadows_count++];
            keep->place = *place;
            keep->task = present_task;
        } else {
            lost = STORE_SHADOWS;
        }
        TSTR = run;
    }
}

/* the task a kept draw names once the task that made it is deleted with no
 * destructor. a task made in the freed slot so takes none of its draws. no
 * destructor released their textures, so the pictures still replay the deleted
 * task's 2D and njDrawSprite3D sprites, but for a kind whose step 1 sprite
 * stands for its step 0 draws. the drawers of the Chaos fights' sparks and
 * trails delete themselves as they draw, a new drawer each step, so each
 * takes an empty destructor, and the second picture shows step 1's drawer's
 * sprites alone. deleted_task has no marks, so the pass holds none of the
 * deleted task's other draws */
static struct task deleted_task;

/* the task a kept draw names once its own is deleted with a destructor, or
 * after a sprite its step drew on step 1 between present_untimed's begin and
 * end, which stands for the draw */
static struct task released_task;

/* TRUE where task is released_task, or is killed and has a destructor. a
 * destructor may release what the task's draws take, so no picture replays
 * them */
static int released(const struct task *task)
{
    return task == &released_task ||
           (task != NULL && task->step == task_destroy &&
            task->destructor != NULL);
}

/* key each of list's draws that task made to now. it stays out of line, so
 * that present_forget keeps its place in config/1st_read/order.txt */
static void draws_forget(struct draws *list, const struct task *task,
                         struct task *now) __attribute__((noinline));
static void draws_forget(struct draws *list, const struct task *task,
                         struct task *now)
{
    int i;

    for (i = 0; i < list->count; i++) {
        if (list->task[i] == task) {
            list->task[i] = now;
        }
    }
}

/* key each of flats' draws that task made to now. a draw no task made keeps
 * null, and no picture skips it */
static void flats_forget(struct flats *flats, const struct task *task,
                         struct task *now)
{
    int i;

    for (i = 0; i < flats->count; i++) {
        if (flats->flat[i].task == task) {
            flats->flat[i].task = now;
        }
    }
}

/* drop each shadow step 1 kept for task */
static void shadows_forget(const struct task *task)
{
    int kept = 0;
    int i;

    for (i = 0; i < shadows_count; i++) {
        if (shadows[i].task != task) {
            shadows[kept++] = shadows[i];
        }
    }
    shadows_count = kept;
}

void present_forget(struct task *task)
{
    struct task *now =
        task->destructor == NULL ? &deleted_task : &released_task;
    Uint32 *mark;
    Uint32 marks = 0;
    Uint8 run;

    if (keeping == KEEP_NONE) {
        return;
    }
    run = timer_stop();
    mark = marks_find(task);
    if (mark != NULL) {
        marks = *mark;
        *mark = 0;
    }
    if (task == first_task) {
        first_task = NULL;
    }
    /* a sprite the task's step drew on step 1 between present_untimed's
     * begin and end stands for its step 0 draws of that kind, as its marks
     * say: njDrawSprite3D's for its sprites in first_draws, and
     * njDrawSprite2D's for its 2D in first_flats. the marks go with the
     * task, so those draws go to released_task, and the second picture
     * replays none of them. of a deleted task's first_draws it replays only
     * the sprites */
    draws_forget(&first_draws, task,
                 marks & DREW_SPRITE ? &released_task : now);
    draws_forget(&later_draws, task, now);
    flats_forget(&first_flats, task, marks & DREW_FLAT ? &released_task : now);
    flats_forget(&later_flats, task, now);
    shadows_forget(task);
    rewind_forget(task);
    TSTR = run;
}

/* the sum of the five display lists' write pointers. a draw moves its list's
 * pointer by the bytes it sends. the sum's change over a run of draws so
 * counts what they sent. on a host it is port_draws_sent, the count of draws
 * its adapter took */
static Uint32 lists_end(void)
{
#ifdef DREAMCAST
    PKMDWORD *end = _nj_vertex_buffer_.pCurrentPtr;

    return (Uint32)end[KM_OPAQUE_POLYGON] + (Uint32)end[KM_OPAQUE_MODIFIER] +
           (Uint32)end[KM_TRANS_POLYGON] + (Uint32)end[KM_TRANS_MODIFIER] +
           (Uint32)end[KM_PUNCHTHROUGH_POLYGON];
#else
    return port_draws_sent;
#endif
}

static void present_wide(Float anchor, Int cover)
{
    port_wide_anchor = anchor;
    port_wide_cover = cover;
}

/* run task's step on step 0. mark task DREW_FIRST where its step sent more
 * than the steps it ran, and DREW_OTHER too where what it sent past them is
 * more than the njDrawSprite3D sprites it sent past theirs. a task marked
 * DREW_FIRST, or still first_task, adds to its marks the counts its step
 * took. those exclude the steps it ran. a task that sent nothing of its own
 * and isn't first_task adds none. the pass then takes its callback to need
 * none. a task deleted in its step, by that step or by one it ran, takes no
 * mark, and nor does a task made at its address since: present_forget
 * leaves the step's measure no task. the step's sends and counts still go
 * to its outer measure, so the step that ran it takes none of them for its
 * own. timer 1 stops across all but the step. it stays out of line, a row
 * of the present kernel in config/1st_read/kernel.txt: present_run, which
 * runs it for a task with no callback, so keeps the kernel in its window,
 * and step_first, in the last code, runs it for each other task */
static void step_measured(struct task *task, void (*step)(struct task *task))
    __attribute__((noinline));
static void step_measured(struct task *task, void (*step)(struct task *task))
{
    Uint8 run = timer_stop();
    Uint32 sprites = port_sprites_sent;
    struct measure measure;
    Uint32 began;
    Uint32 spent;
    Uint32 sent;
    Uint32 *mark;

    measure.outer = measuring;
    measure.task = task;
    measure.sent = 0;
    measure.sprites = 0;
    measure.spent = 0;
    measuring = &measure;
    sent = lists_end();
    began = syTmrGetCount();
    TSTR = run;
    step(task);
    run = timer_stop();
    spent = syTmrGetCount() - began;
    sent = lists_end() - sent;
    sprites = port_sprites_sent - sprites;
    measuring = measure.outer;
    if (measure.task != NULL) {
        if (sent != measure.sent) {
            mark =
                marks_add(task, sent - measure.sent == sprites - measure.sprites
                                    ? DREW_FIRST
                                    : DREW_FIRST | DREW_OTHER);
        } else {
            mark = task == first_task ? first_mark : NULL;
        }
        if (mark != NULL) {
            *mark += (spent - measure.spent) << SPENT_SHIFT;
        }
    }
    measuring->sent += sent;
    measuring->sprites += sprites;
    measuring->spent += spent;
    TSTR = run;
}

/* TRUE where a run of step is task's own step, the pass may call task's
 * callback with a whole work, and no other callback draws from task's work
 * or beside it as one of a family: task has no child, and no parent whose
 * callback the pass calls. each member of such a family draws from the
 * frame's last work */
LINKED_LAST(rewindable)
static int rewindable(const struct task *task, void (*step)(struct task *task))
{
    return step == task->step && step != task_destroy && callback_draws(task) &&
           task->work != NULL && task->child == NULL &&
           (task->parent == NULL || !callback_draws(task->parent));
}

/* TRUE where task's bit of bits is set */
LINKED_LAST(bit_set)
static int bit_set(const Uint32 *bits, const struct task *task)
{
    Uint32 slot = marks_slot(task);

    return (bits[slot >> 5] >> (slot & 31)) & 1;
}

/* set task's bit of bits */
LINKED_LAST(bit_put)
static void bit_put(Uint32 *bits, const struct task *task)
{
    Uint32 slot = marks_slot(task);

    bits[slot >> 5] |= 1U << (slot & 31);
}

/* begin watch, of task's work as its step finds it, inside the watch of the
 * step running. it names no block, and has no slot until step_taken gives
 * it one. it stays out of line, so that step_first and step_taken share one
 * copy of it, and the last code stays short of .rodata's start */
LINKED_LAST(watch_begin)
static void watch_begin(struct watch *watch, struct task *task)
    __attribute__((noinline));
static void watch_begin(struct watch *watch, struct task *task)
{
    watch->outer = watching;
    watch->task = task;
    watch->work = task->work;
    watch->early = 0;
    watch->drew = 0;
    watch->strict = bit_set(candidates, task);
    watch->block = NULL;
    watch->words = 0;
    watch->read = 0;
    watch->slot = NULL;
    watch->base = reads_used;
    words_copy(&watch->found, task->work, WORK_WORDS);
    watching = watch;
}

/* arm task: on step 0 its step drew its work as watch found it, then
 * changed the fields of late. its slot keeps them, the mode and submode the
 * step found, the pose the step left, and the block the step named, which a
 * later step is yet to keep. a player draws from its record and shapes too,
 * so none is armed. a task armed twice ran its step twice on step 0, and
 * its slot is void. a slot that is void, for a task deleted or drawn by
 * name, stays void. a task with no slot takes one while fewer than
 * REWIND_MOST are taken where late holds the pose, and while fewer than
 * REWIND_COUNTS are where it holds none: the tasks that only count, or
 * draw from a block that alone changes, leave the other slots to those the
 * pose's own rule arms. the callback of a task it doesn't arm finds the
 * frame's last work */
LINKED_LAST(rewind_arm)
static void rewind_arm(struct task *task, void (*step)(struct task *task),
                       const struct watch *watch, Uint32 late)
{
    struct rewind *slot;
    int i;

    for (i = 0; i < PLAYER_COUNT; i++) {
        if (player_tasks[i] == task) {
            return;
        }
    }
    slot = rewind_slot(task, (late & FIELD_POSE) ? REWIND_MOST : REWIND_COUNTS);
    if (slot == NULL) {
        return;
    }
    if (slot->state != REWIND_NONE) {
        slot->state = REWIND_VOID;
        return;
    }
    slot->step = step;
    slot->mode = watch->found.mode;
    slot->submode = watch->found.submode;
    slot->late = late;
    slot->taken = 0;
    slot->block = watch->block;
    slot->words = watch->words;
    slot->kept = NULL;
    slot->block_step = 0;
    slot->given = FALSE;
    words_copy(slot->left, POSE(task->work), POSE_WORDS);
    slot->state = REWIND_ARMED;
    bit_put(armed, task);
}

/* step_measured's run of the step of a task with a callback on step 0, with
 * a watch of its work where rewindable gives it one. where the draws the
 * watch saw found the pose as the step did and the step then changed a
 * field, the step names its task a candidate for the next frame, and a task
 * that is a candidate already is armed for the fields changed. where one of
 * those draws found a field changed, the pose is the one field of the work
 * that counts: the step is one that changes fields on both sides of its
 * draws, which the note at the top holds to the pose's own rule. a block
 * the step named by present_read counts by itself, whatever the draws
 * found of the work: where one of them found it as the step's first call
 * did, none found it changed and the step then changed it, the task is
 * named and armed for FIELD_BLOCK too. the room the watch took in reads
 * goes back as it ends. timer 1 runs on across rewindable's test, as
 * across present_record's, and stops while the watch begins and ends. a
 * task with no watch pays neither stop. it stays out of line, in the last
 * code, so that present_run keeps the present kernel in its window in
 * config/1st_read/kernel.txt */
LINKED_LAST(step_first)
static void step_first(struct task *task, void (*step)(struct task *task))
    __attribute__((noinline));
static void step_first(struct task *task, void (*step)(struct task *task))
{
    struct watch watch;
    Uint32 late;
    Uint8 run;

    if (!rewindable(task, step)) {
        /* a run by name of a task its own step armed: the draw it makes
         * shows the pose that step left, and the first picture has it, so
         * the slot is void */
        if (step != task->step && bit_set(armed, task)) {
            run = timer_stop();
            rewind_void(task);
            TSTR = run;
        }
        step_measured(task, step);
        return;
    }
    run = timer_stop();
    watch_begin(&watch, task);
    TSTR = run;
    step_measured(task, step);
    run = timer_stop();
    watching = watch.outer;
    /* a step that let its work go, or took another, leaves nothing to
     * compare */
    if (watch.task != NULL && task->work == watch.work) {
        late = 0;
        if (watch.drew > 0) {
            late = fields_changed(&watch.found, task->work);
            if (watch.early != 0) {
                late &= FIELD_POSE;
            }
        }
        if (watch.read == 2 &&
            !words_same(watch.kept, watch.block, watch.words)) {
            late |= FIELD_BLOCK;
        }
        if (late != 0) {
            if (watch.strict) {
                rewind_arm(task, step, &watch, late);
            }
            bit_put(named, task);
        }
    }
    reads_used = watch.base;
    TSTR = run;
}

/* where each player's work is, which a task that carries one by hand writes
 * in its step, as the handle lift and the rocket do */
struct places {
    const struct task_work *work[PLAYER_COUNT];
    NJS_POINT3 pos[PLAYER_COUNT];
};

LINKED_LAST(place_work)
static const struct task_work *place_work(int player)
{
    return player_tasks[player] != NULL ? player_tasks[player]->work : NULL;
}

LINKED_LAST(places_get)
static void places_get(struct places *places)
{
    int i;

    for (i = 0; i < PLAYER_COUNT; i++) {
        places->work[i] = place_work(i);
        if (places->work[i] != NULL) {
            places->pos[i] = places->work[i]->pos;
        }
    }
}

/* TRUE where a player's work moved, came or went since places_get */
LINKED_LAST(places_moved)
static int places_moved(const struct places *places)
{
    const struct task_work *work;
    int i;

    for (i = 0; i < PLAYER_COUNT; i++) {
        work = place_work(i);
        if (work != places->work[i] ||
            (work != NULL &&
             memcmp(&work->pos, &places->pos[i], sizeof(NJS_POINT3)) != 0)) {
            return TRUE;
        }
    }
    return FALSE;
}

/* keep for the pass the work watch found as its task's step began, on a later
 * step. the task takes it once a step, where the step ran the step step 0 ran
 * and found the mode step 0 found. a third step's take replaces step 1's, so
 * the pass draws what the frame's last step found. spoiled is TRUE where
 * another task's step placed a child between its own steps, as a parent that
 * draws nothing may: its siblings would draw a step past it. it is TRUE too
 * where the step left the task with another step or a child, or moved a player
 * by hand: such a rider would lead the task by a step. so it is where the step
 * left the task another work, or none: found is of the work the step began
 * with. a step that found another submode than step 0's step found leaves the
 * task the pose alone, with neither the wider set nor a block, and a task with
 * no pose to be given nothing. so does a step that leaves late empty by its
 * present_read, as read_watch says */
LINKED_LAST(rewind_take)
static void rewind_take(struct rewind *slot, const struct watch *watch,
                        void (*step)(struct task *task), int spoiled)
{
    if ((slot->state != REWIND_ARMED && slot->state != REWIND_TAKEN) ||
        slot->taken == frame_step || slot->step != step ||
        slot->mode != watch->found.mode || spoiled) {
        slot->state = REWIND_VOID;
        return;
    }
    if (slot->submode != watch->found.submode) {
        slot->late &= FIELD_POSE;
    }
    if (slot->late == 0) {
        slot->state = REWIND_VOID;
        return;
    }
    words_copy(&slot->found, &watch->found, WORK_WORDS);
    words_copy(slot->left, POSE(watch->task->work), POSE_WORDS);
    slot->taken = (Uint8)frame_step;
    slot->state = REWIND_TAKEN;
}

/* run a later step's step of a task with a slot, and keep the work the step
 * found. the watch has the slot, where the step's present_read keeps its
 * block. timer 1 stops across all but the step. it stays out of line, so
 * that step_later saves no register for it where a task has no slot */
LINKED_LAST(step_taken)
static void step_taken(struct task *task, void (*step)(struct task *task),
                       struct rewind *slot) __attribute__((noinline));
static void step_taken(struct task *task, void (*step)(struct task *task),
                       struct rewind *slot)
{
    struct watch watch;
    struct places places;
    Uint8 run = timer_stop();
    int placed = task->parent != NULL && slot->state != REWIND_VOID &&
                 !pose_same(slot->left, task->work);

    places_get(&places);
    watch_begin(&watch, task);
    watch.slot = slot;
    TSTR = run;
    step(task);
    run = timer_stop();
    watching = watch.outer;
    /* a step that deleted its task has left its slot void. one that let its
     * work go, or took another, spoils it */
    if (watch.task != NULL) {
        rewind_take(slot, &watch, step,
                    placed || task->work != watch.work ||
                        !rewindable(task, step) || places_moved(&places));
    }
    TSTR = run;
}

/* run task's step on a later step of a split frame whose step 0 armed a
 * task. the own step of a task with a slot runs by step_taken. a run by
 * name is no step of the task's own, and keeps no work. timer 1 runs on
 * across the test of task's armed bit, its step and its work, and stops
 * across the look for the slot, which only a task that passes them takes.
 * it stays out of line, in the last code, so that present_run keeps the
 * present kernel in its window */
LINKED_LAST(step_later)
static void step_later(struct task *task, void (*step)(struct task *task))
    __attribute__((noinline));
static void step_later(struct task *task, void (*step)(struct task *task))
{
    struct rewind *slot = NULL;
    Uint8 run;

    if (bit_set(armed, task) && step == task->step && task->work != NULL) {
        run = timer_stop();
        slot = rewind_slot(task, 0);
        TSTR = run;
    }
    if (slot != NULL) {
        step_taken(task, step, slot);
    } else {
        step(task);
    }
}

/* rewind_draw's call ahead of task's callback in the pass, once
 * records_keep has kept its work. it gives the work what the task's last
 * step found, where its slot took that and the task's step and mode stand.
 * it gives none to a task with a child, or with a parent whose callback
 * the pass calls, though either came after the task's last step: a family
 * draws from the frame's last work. records_put puts the frame's last work
 * back.
 *
 * the wider set, the tick, the timer and the vars, goes whole or not at
 * all. it goes where late holds any of it and three tests pass. the submode
 * stands as step 0's step found it. each field that differs from what the
 * last step found is one of late: step 0's step changed no other on a step
 * that drew, so nothing says which side of the last step's draws another
 * change lies. no word of the vars that changed addresses RAM, as the last
 * step began or as the frame ends: vars hold pointers, and the step may
 * have freed what one named. a task that fails a test keeps the pose, where
 * late holds it, and its callback finds the rest as the frame left it.
 *
 * the pose goes where late holds it. a kind of task may lay its own record
 * over its work, with a pointer where another kind keeps an angle or a
 * place. so a task with a word of its pose that changed and addresses RAM
 * is given nothing.
 *
 * it returns the slot where the callback's present_read may take the block
 * the slot kept, and else null. the block goes where late holds it, the
 * submode stands, and the task's last step kept it: a step that made no
 * call of present_read kept none. it reads nothing through the block's
 * address, which the callback is yet to name */
LINKED_LAST(rewind_give)
static struct rewind *rewind_give(struct task *task)
{
    struct rewind *slot;
    struct task_work *work = task->work;
    Uint32 give;

    if (work == NULL) {
        return NULL;
    }
    slot = rewind_slot(task, 0);
    if (slot == NULL || slot->state != REWIND_TAKEN ||
        task->step != slot->step || work->mode != slot->mode ||
        task->child != NULL ||
        (task->parent != NULL && callback_draws(task->parent))) {
        return NULL;
    }
    give = slot->late;
    if (work->submode != slot->submode) {
        give &= FIELD_POSE;
    } else if ((give & FIELDS_WIDER) &&
               ((fields_changed(&slot->found, work) & ~give) ||
                ram_changed(VARS(&slot->found), VARS(work), VARS_WORDS))) {
        give &= ~FIELDS_WIDER;
    }
    if (give & FIELD_POSE) {
        if (ram_changed(POSE(&slot->found), POSE(work), POSE_WORDS)) {
            return NULL;
        }
        words_copy(POSE(work), POSE(&slot->found), POSE_WORDS);
    }
    if (give & FIELDS_WIDER) {
        work->tick = slot->found.tick;
        work->timer = slot->found.timer;
        words_copy(VARS(work), VARS(&slot->found), VARS_WORDS);
        rewound = task;
    }
    return (give & FIELD_BLOCK) && slot->block_step == slot->taken ? slot
                                                                   : NULL;
}

/* present_draw's call of task's callback in the pass, where a task was
 * armed. the callback finds what rewind_give gives its work. while it runs,
 * giving is the slot whose block its present_read may take, and rewound the
 * task where rewind_give gave it the wider set, and else null. once it ends,
 * the frame's last bytes go back into a block this call took, as records_put
 * puts back the work: whatever the callback wrote there since it took the
 * block goes with them. read_give clears giving where it takes the block, so
 * a call of task's callback inside the one that took it finds the block as
 * that call has it, and puts nothing back. giving and rewound then go back
 * to what the callback running around this one had, so a callback that draws
 * another task through present_draw keeps its own answers and its block after
 * that call. it stays out of line, in the last code, so that present_draw
 * keeps its place in config/1st_read/order.txt */
LINKED_LAST(rewind_draw)
static void rewind_draw(struct task *task, void (*draw)(struct task *task))
    __attribute__((noinline));
static void rewind_draw(struct task *task, void (*draw)(struct task *task))
{
    struct rewind *outer = giving;
    const struct task *outer_rewound = rewound;
    struct rewind *slot;

    rewound = NULL;
    slot = rewind_give(task);
    giving = slot;
    draw(task);
    if (slot != NULL && giving == NULL) {
        memcpy(slot->block, slot->kept, slot->words * sizeof(Uint32));
    }
    giving = outer;
    rewound = outer_rewound;
}

/* present_read's work on a step, inside task's own watch, with timer 1
 * stopped. the step's first call keeps the block as it finds it. on step 0
 * the copy lies above the store's top, and goes as the watch ends. on a
 * later step it lies in room the slot keeps to the frame's end, and only
 * where step 0 armed the task for this block and the slot isn't void. a
 * later call of the step is a draw point too, and must find the block as
 * kept has it.
 *
 * it refuses a block it can't keep: one that is null or empty, lies off a
 * word's boundary, is longer than the room reads has left, or on a later
 * step isn't the block step 0 named. a block refused, a block a later call
 * finds changed and a second block are each no block for the frame: step 0
 * arms its task for none, and a later step takes FIELD_BLOCK out of its
 * slot's late. the pose and the wider set go as they would with no call.
 * the runtime's memcpy keeps the block: engine/tests/present.c watches
 * that copy, to hold timer 1 stopped across it */
LINKED_LAST(read_watch)
static void read_watch(struct watch *watch, Uint32 *block, Uint32 bytes)
{
    struct rewind *slot = watch->slot;
    Uint32 words = bytes / sizeof(Uint32);
    Uint32 *kept;

    if (watch->read < 0 || (slot != NULL && (slot->state == REWIND_VOID ||
                                             !(slot->late & FIELD_BLOCK)))) {
        return;
    }
    if (watch->read != 0) {
        if (block == watch->block && bytes == watch->words * sizeof(Uint32) &&
            words_same(watch->kept, block, watch->words)) {
            return;
        }
    } else if (block != NULL && bytes != 0 &&
               (((Uint32)block | bytes) & (sizeof(Uint32) - 1)) == 0 &&
               (slot == NULL ||
                (block == slot->block && words == slot->words))) {
        kept = slot != NULL ? slot->kept : NULL;
        if (kept == NULL && words <= (Uint32)(READS_WORDS - reads_used)) {
            kept = &reads[reads_used];
            reads_used += (int)words;
        }
        if (kept != NULL) {
            memcpy(kept, block, bytes);
            watch->block = block;
            watch->words = (Uint16)words;
            watch->kept = kept;
            watch->read = 1;
            if (slot != NULL) {
                slot->kept = kept;
                slot->block_step = (Uint8)frame_step;
            }
            return;
        }
        /* an armed task's block found no room, as a task may find no slot */
        if (slot != NULL) {
            rewinds_full = TRUE;
        }
    }
    watch->read = -1;
    if (slot != NULL) {
        slot->late &= ~FIELD_BLOCK;
    }
}

/* present_read's work in the pass, for the callback of the task whose slot
 * is giving: exchange block with what the slot kept, once. it does so only
 * where block is the block the task's steps named, and no word that
 * differs between the two addresses RAM: the block may hold a pointer, and
 * a step may have freed what an earlier one named. it then clears giving, so
 * the call that took the block takes nothing more, and its rewind_draw alone
 * puts the frame's last bytes back */
LINKED_LAST(read_give)
static void read_give(struct rewind *slot, Uint32 *block, Uint32 bytes)
{
    Uint32 word;
    int i;

    if (slot->given || block != slot->block ||
        bytes != slot->words * sizeof(Uint32) ||
        ram_changed(slot->kept, block, slot->words)) {
        return;
    }
    for (i = 0; i < slot->words; i++) {
        word = block[i];
        block[i] = slot->kept[i];
        slot->kept[i] = word;
    }
    slot->given = TRUE;
    giving = NULL;
}

/* present_read's work where a watch runs or the pass draws. in the pass it
 * is for the callback of the task whose slot is giving, and on a step for
 * the task whose own watch runs: any other call names nothing. timer 1 runs
 * on across those tests, as across present_plain's, and stops across
 * read_watch. it stays out of line, so that present_read's two tests save
 * no register at 30 fps */
LINKED_LAST(read_named)
static void read_named(struct task *task, Uint32 *block, Uint32 bytes)
    __attribute__((noinline));
static void read_named(struct task *task, Uint32 *block, Uint32 bytes)
{
    struct watch *watch = watching;
    Uint8 run;

    if (frame_redrawing) {
        if (giving != NULL && present_task == task) {
            read_give(giving, block, bytes);
        }
        return;
    }
    if (watch->task != task) {
        return;
    }
    run = timer_stop();
    read_watch(watch, block, bytes);
    TSTR = run;
}

LINKED_LAST(present_read)
void present_read(struct task *task, void *block, Uint32 bytes)
{
    /* neither holds at 30 fps, where the call ends here */
    if (frame_redrawing || watching != NULL) {
        read_named(task, block, bytes);
    }
}

LINKED_LAST(present_rewound)
int present_rewound(const struct task *task)
{
    return frame_redrawing && present_task == task && rewound == task;
}

LINKED_LAST(present_plain)
void present_plain(void)
{
    struct watch *watch = watching;
    Uint8 run;

    if (watch == NULL || watch->task != present_task) {
        return;
    }
    run = timer_stop();
    /* step_first neither arms nor names a task whose watch's drew and read
     * are -1. a later step's task has a slot, which is void from here on */
    watch->drew = -1;
    watch->read = -1;
    rewind_void(present_task);
    TSTR = run;
}

/* Keep room for both states of block. For a mesh the block is its UV
 * pointer and one copy of the coordinates follows both pointers. */
LINKED_LAST(found_take)
static struct found *found_take(void *block, Uint32 bytes, Uint32 pairs)
{
    struct found *found;

    /* the pass gives the blocks the frame's last step named, so the blocks
     * an earlier step named give their room back, as present_second gives
     * them back where the frame's last step named none */
    if (founds != NULL && founds_step != frame_step) {
        first_draws.top = founds_top;
        founds = NULL;
    }
    if (founds == NULL) {
        founds_step = frame_step;
        founds_top = first_draws.top;
    }
    /* Bound both sizes before adding them. Even three copies of the
     * entire store fit in a Uint32. store_take checks the actual room. */
    found =
        bytes <= first_draws.top && pairs <= first_draws.top / sizeof(NJS_COLOR)
            ? store_take(&first_draws, sizeof(struct found) + 2 * bytes +
                                           pairs * sizeof(NJS_COLOR))
            : NULL;
    if (found == NULL) {
        founds_lost++;
    } else {
        found->next = founds;
        found->task = present_task;
        found->block = block;
        found->bytes = bytes;
        founds = found;
    }
    return found;
}

/* Most blocks are now a texture ID or a UV pointer. An aligned word
 * needs one load and one store. A step can still name any byte range. */
static inline __attribute__((always_inline)) void
found_copy(void *to, const void *from, Uint32 bytes)
{
#ifdef DREAMCAST
    if (bytes == sizeof(Uint32) && !(((uintptr_t)to | (uintptr_t)from) & 3)) {
        __builtin_memcpy(__builtin_assume_aligned(to, 4),
                         __builtin_assume_aligned(from, 4), sizeof(Uint32));
        return;
    }
#endif
    memcpy(to, from, bytes);
}

LINKED_LAST(present_found)
void present_found(void *block, Uint32 bytes)
{
    struct found *found;
    Uint8 run;

    /* the pass runs at frame_step 0, so a callback names nothing */
    if (!frame_split || frame_step == 0) {
        return;
    }
    run = timer_stop();
    found = found_take(block, bytes, 0);
    if (found != NULL) {
        found_copy(FOUND_BYTES(found, FALSE), block, bytes);
    }
    TSTR = run;
}

LINKED_LAST(present_found_uv)
void present_found_uv(NJS_MESHSET *mesh, Uint32 pairs)
{
    struct found *found;
    NJS_COLOR *copy;
    Uint8 run;

    if (!frame_split || frame_step == 0) {
        return;
    }
    run = timer_stop();
    found = found_take(&mesh->vertuv, sizeof(copy), pairs);
    if (found != NULL) {
        copy = (NJS_COLOR *)(FOUND_BYTES(found, TRUE) + sizeof(copy));
        memcpy(copy, mesh->vertuv, pairs * sizeof(*copy));
        found_copy(FOUND_BYTES(found, FALSE), &copy, sizeof(copy));
    }
    TSTR = run;
}

/* present_second's calls around the pass's callbacks, where a step named a
 * block. where found is TRUE it keeps each block's bytes, the frame's last,
 * and then puts in each block what the step found. where found is FALSE it
 * puts the frame's last back. every block's last bytes are kept ahead of
 * the first change. so two entries that name the same bytes still put back
 * what the frame left, and the callbacks find those bytes as the step that
 * named them first found them. it stays out of line, in the last code, so
 * that a pass no step named a block for never enters the last code */
LINKED_LAST(founds_put)
static void founds_put(int found) __attribute__((noinline));
static void founds_put(int found)
{
    struct found *each;

    if (found) {
        for (each = founds; each != NULL; each = each->next) {
            if (each->block != NULL) {
                found_copy(FOUND_BYTES(each, TRUE), each->block, each->bytes);
            }
        }
    }
    for (each = founds; each != NULL; each = each->next) {
        if (each->block != NULL) {
            found_copy(each->block, FOUND_BYTES(each, !found), each->bytes);
        }
    }
}

void present_run(struct task *task, void (*step)(struct task *task))
{
    struct task *outer = present_task;
    /* a root task's step starts and ends at WIDE_MIDDLE and FALSE. a child's,
     * which its parent's step runs, starts and ends at what the parent set */
    Float anchor = outer != NULL ? port_wide_anchor : WIDE_MIDDLE;
    Int cover = outer != NULL ? port_wide_cover : FALSE;

    if (frame_redrawing) {
        return;
    }
    present_wide(anchor, cover);
    present_task = task;
    if (keeping == KEEP_FIRST && frame_step == 0) {
        /* no watch takes a task with no callback, which so runs its step by
         * step_measured, in the present kernel */
        if (callback_draws(task)) {
            step_first(task, step);
        } else {
            step_measured(task, step);
        }
    } else if (rewinding) {
        step_later(task, step);
    } else {
        step(task);
    }
    present_task = outer;
    present_wide(anchor, cover);
}

/* the records of a task that the pass puts back after its callback, through
 * the task's pointers as the callback ends: its work, a whole task_work, and
 * a player's motion, record and shapes. so the callback leaves each record
 * where it is, as port.h's present_draw says. a watch copies the work whole
 * too, as a step that may take one begins. task_alloc_work gives each work
 * whole. Red Mountain's puffs take a shorter record of their own for theirs,
 * and have no callback, which both copies need */
struct records {
    struct task_work work;
    struct task_motion motion;
    struct player record;
    struct collision_shape shapes[SHAPES_KEPT];
    /* the player's record, or null, and the shapes kept */
    struct player *player;
    int shapes_kept;
};

/* keep task's records. it returns TRUE, or FALSE where a player's shapes don't
 * fit, which loses the second picture */
static int records_keep(struct records *keep, const struct task *task)
{
    int i;

    keep->player = NULL;
    keep->shapes_kept = 0;
    if (task->work != NULL) {
        words_copy(&keep->work, task->work,
                   sizeof(struct task_work) / sizeof(Uint32));
    }
    for (i = 0; i < PLAYER_COUNT; i++) {
        if (player_tasks[i] == task && player_records[i] != NULL) {
            keep->player = player_records[i];
        }
    }
    if (keep->player == NULL) {
        return TRUE;
    }
    keep->motion = *task->motion;
    keep->record = *keep->player;
    if (task->work != NULL && task->work->collision != NULL) {
        keep->shapes_kept = task->work->collision->count;
        if (keep->shapes_kept > shapes_most) {
            shapes_most = keep->shapes_kept;
        }
        if (keep->shapes_kept > SHAPES_KEPT) {
            lost = STORE_SHAPES;
            return FALSE;
        }
        memcpy(keep->shapes, task->work->collision->shapes,
               keep->shapes_kept * sizeof(struct collision_shape));
    }
    return TRUE;
}

static void records_put(const struct records *keep, struct task *task)
{
    if (task->work != NULL) {
        words_copy(task->work, &keep->work,
                   sizeof(struct task_work) / sizeof(Uint32));
    }
    if (keep->player == NULL) {
        return;
    }
    *task->motion = keep->motion;
    *keep->player = keep->record;
    if (keep->shapes_kept != 0) {
        memcpy(task->work->collision->shapes, keep->shapes,
               keep->shapes_kept * sizeof(struct collision_shape));
    }
}

/* stop the pass where its callbacks, given need counts more from now, would
 * end past pass_end. stopped_at keeps when they would end. it returns TRUE
 * where the pass has stopped, now or before */
static int pass_stop(Uint32 need)
{
    Uint32 now;

    if (!stopped) {
        now = syTmrGetCount();
        if ((Sint32)(now + need - pass_end) > 0) {
            stopped = TRUE;
            stopped_at = now + need;
        }
    }
    return stopped;
}

void present_draw(struct task *task, void (*draw)(struct task *task))
{
    struct task *outer = present_task;
    struct records keep;
    Uint32 *mark;

    /* a callback starts and ends at WIDE_MIDDLE and FALSE, since
     * task_draw_all, which calls each, runs outside every task */
    if (!frame_redrawing) {
        if (draw != NULL) {
            present_wide(WIDE_MIDDLE, FALSE);
            draw(task);
            present_wide(WIDE_MIDDLE, FALSE);
        }
        return;
    }
    /* a killed task draws nothing. the pass calls no callback of the camera
     * task. the underwater tint it draws shows in each picture already, from
     * both steps. it clears camera_in_dry_box too, which a step sets */
    if (task->step == task_destroy ||
        (camera_work != NULL && task->work == camera_work)) {
        return;
    }
    mark = marks_find(task);
    if (mark != NULL && (*mark & DREW_LATER)) {
        return;
    }
    if (callback_draws(task)) {
        /* the pass calls no callback of a task whose step drew nothing on step
         * 0. nor does it call one whose step drew only njDrawSprite3D sprites,
         * on step 0 and after it, whatever the steps it ran drew. its later
         * sprites stand for the callback's.
         * the pass takes each callback to need what its step took on step 0.
         * it stops before one that would end late */
        if (mark == NULL || !(*mark & DREW_FIRST) ||
            (*mark & (DREW_OTHER | SPRITES_LATER)) == SPRITES_LATER ||
            pass_stop(*mark >> SPENT_SHIFT) || !records_keep(&keep, task)) {
            return;
        }
        present_wide(WIDE_MIDDLE, FALSE);
        present_task = task;
        /* the test stays here, so that a pass with no task armed never enters
         * the last code */
        if (rewinds_used != 0) {
            rewind_draw(task, draw);
        } else {
            draw(task);
        }
        present_task = outer;
        records_put(&keep, task);
        present_wide(WIDE_MIDDLE, FALSE);
        return;
    }
    if (mark != NULL) {
        *mark |= HOLDS;
    }
}

int present_drawing(const struct task *task)
{
    return frame_redrawing && present_task == task;
}

/* v turned by m's rotation, as a row times m's first three rows and
 * columns. on the Dreamcast, SH4ZAM's shz_mat4x4_transform_vec3 takes m's
 * rows as its columns, and sums the products by FMUL and FMAC */
static NJS_VECTOR turned(const Float *m, const NJS_VECTOR *v)
{
    NJS_VECTOR to;

#ifdef DREAMCAST
    shz_vec3_t moved =
        shz_mat4x4_transform_vec3((const shz_mat4x4_t *)m, zam_load_vec3(v));

    to.x = moved.x;
    to.y = moved.y;
    to.z = moved.z;
#else
    to.x = v->x * m[0] + v->y * m[4] + v->z * m[8];
    to.y = v->x * m[1] + v->y * m[5] + v->z * m[9];
    to.z = v->x * m[2] + v->y * m[6] + v->z * m[10];
#endif
    return to;
}

/* the move from the view from to the view now: from's inverse times the view
 * now. a matrix made under from is a world times from. that matrix times the
 * move is the world times the view now. from is a view matrix of Ninja's:
 * njSetView and njSetCamera make one of turns and a move, and then scale it
 * by -1 in x and y, so its first three rows hold an orthonormal turn and its
 * last column holds (0, 0, 0, 1). on the Dreamcast, SH4ZAM's
 * shz_mat4x4_inverse_rigid inverts such a matrix by the transpose of its turn.
 * it clobbers XMTRX, the current matrix, which waits in keep meanwhile. a
 * build without NDEBUG traps on a from off 8 */
static void view_move(NJS_MATRIX *move, const NJS_MATRIX *from)
{
#ifdef DREAMCAST
    shz_mat4x4_t keep;
    shz_mat4x4_t inverse;

    assert((uintptr_t)from % 8 == 0);
    shz_xmtrx_store_4x4(&keep);
    shz_mat4x4_inverse_rigid((const shz_mat4x4_t *)from, &inverse);
    shz_xmtrx_load_4x4(&keep);
#else
    NJS_MATRIX inverse;

    matrix_copy(&inverse, from);
    njInvertMatrix(&inverse);
#endif
    matrix_copy(move, &_nj_view_matrix_);
    njMultiMatrix(move, (NJS_MATRIX *)&inverse);
}

/* TRUE where a picture replays draw, which task's step made, or no task's
 * where task is null. the first picture replays each of the last frame's
 * later sprites. the second replays each of step 0's njDrawSprite3D sprites,
 * but those of a task marked DREW_SPRITE. a sprite of no task's marks none,
 * and each picture replays it. the second replays step 0's other draws where
 * the pass holds their task. neither replays a draw whose task has a
 * destructor and was killed or deleted. the destructor may release the
 * draw's textures */
static int replays(const sa_draw_kept *draw, const struct task *task,
                   int second)
{
    const Uint32 *mark;

    if (released(task)) {
        return FALSE;
    }
    if (!second || task == NULL) {
        return TRUE;
    }
    mark = marks_find(task);
    if (draw->kind == PRESENT_NJ_SPRITE) {
        return mark == NULL || !(*mark & DREW_SPRITE);
    }
    return mark != NULL && (*mark & HOLDS);
}

/* draw again each of list's draws that the picture replays, moved from its
 * view to the view now. second is TRUE for the second picture. the current
 * matrix goes back after, since particle_draw_all draws through it. a replay
 * keeps nothing, so present_sprite keeps none of its sprites */
static void draws_replay(struct draws *list, int second)
{
    NJS_MATRIX moves[VIEWS_MOST] __attribute__((aligned(8)));
    NJS_MATRIX current;
    struct draw_shading shading;
    const sa_draw_kept *draw;
    struct kept_sprite *copy;
    /* the view and shading shading was turned for, -1 before the first */
    int shaded_view = -1;
    int shaded_from = -1;
#ifdef DREAMCAST
    /* the view and matrix whose product XMTRX holds, -1 before the first */
    int loaded_view = -1;
    int loaded_matrix = -1;
#endif
    int i;

    for (i = 0; i < list->view_count; i++) {
        view_move(&moves[i], &list->views[i]);
    }
    njGetMatrix(&current);
    sprites_kept = FALSE;
    for (i = 0; i < list->count; i++) {
        draw = (const sa_draw_kept *)list->store + i;
        if (!replays(draw, list->task[i], second)) {
            continue;
        }
        /* the draw's matrix times the move, made in the current matrix */
#ifdef DREAMCAST
        /* no draw the replay makes leaves XMTRX changed: a model's
         * projection puts back the matrix it keeps, and the sprites only
         * read it. so a draw with the view and matrix of the last one
         * replayed finds their product there */
        if (draw->view != loaded_view || draw->matrix != loaded_matrix) {
            shz_xmtrx_load_4x4((const shz_mat4x4_t *)&moves[draw->view]);
            shz_xmtrx_apply_4x4(HELD_ENTRY(list, draw->matrix));
            loaded_view = draw->view;
            loaded_matrix = draw->matrix;
        }
#else
        njSetMatrix(NULL, &moves[draw->view]);
        njMultiMatrix(NULL, HELD_ENTRY(list, draw->matrix));
#endif
        state_put(HELD_ENTRY(list, draw->state));
        if (draw->kind == PRESENT_MODEL) {
            /* the light lies in view space, so it turns with the move. a
             * model with the last one's view and shading takes its light
             * as turned */
            if (draw->view != shaded_view || draw->shade != shaded_from) {
                shading =
                    *(const struct draw_shading *)HELD_ENTRY(list, draw->shade);
                shading.dir = turned(moves[draw->view], &shading.dir);
                shading.base = turned(moves[draw->view], &shading.base);
                shaded_view = draw->view;
                shaded_from = draw->shade;
            }
            draw_put_shading(&shading);
            draw_model((NJS_MODEL *)draw->geometry);
            continue;
        }
        copy = HELD_ENTRY(list, draw->geometry);
        if (draw->kind == PRESENT_SPRITE) {
            sprite_set_depth(copy->depth);
            sprite_draw_3d(&copy->sprite, 0, draw->attr);
        } else {
            njDrawSprite3D(&copy->sprite, 0, draw->attr);
        }
    }
    sprites_kept = TRUE;
    njSetMatrix(NULL, &current);
}

/* draw_flats' call at mark, a layer's marker, in the marker's state: emit the
 * layer for the second picture where fresh is TRUE, and else for the first.
 * it returns the span's last draw, past which the picture goes on. a marker
 * whose owner was deleted with no destructor emits nothing, since emit may
 * read what the owner had, and returns mark: the picture replays the span, as
 * it replays that task's other 2D. it stays out of line, in the last code, so
 * that draw_flats keeps its place in config/1st_read/order.txt */
LINKED_LAST(layer_draw)
static struct flat *layer_draw(struct flat *mark, int fresh)
    __attribute__((noinline));
static struct flat *layer_draw(struct flat *mark, int fresh)
{
    if (mark->task == &deleted_task) {
        return mark;
    }
    mark->layer.emit(fresh ? PICTURE_SECOND : PICTURE_FIRST, mark->layer.value);
    return mark + mark->count;
}

/* draw again each of flats' 2D draws, except a released task's. where fresh is
 * TRUE, it skips too those of a task marked DREW_FLAT. at a layer's marker it
 * calls layer_draw in the marker's state, and goes on past what layer_draw
 * returns: the layer's emit draws in place of its span. present_sprite keeps
 * none of its sprites, as in draws_replay */
static void draw_flats(struct flats *flats, int fresh)
{
    const Uint32 *mark;
    struct flat *draw;
    Uint32 *words;
    NJS_POINT2COL points;
    NJS_SPRITE sprite;

    sprites_kept = FALSE;
    for (draw = flats->flat; draw < flats->flat + flats->count; draw++) {
        if (released(draw->task)) {
            continue;
        }
        if (fresh && draw->task != NULL) {
            mark = marks_find(draw->task);
            if (mark != NULL && (*mark & DREW_FLAT)) {
                continue;
            }
        }
        words = &flats->words[draw->words];
        state_put(&draw->state);
        if (draw->kind == FLAT_LAYER) {
            draw = layer_draw(draw, fresh);
            continue;
        }
        switch (draw->kind) {
        case PRESENT_POLYGON_2D:
            points.p = (NJS_POINT2 *)words;
            points.col = (NJS_COLOR *)(words + draw->count * 2);
            points.tex = draw->attr & NJD_USE_TEXTURE
                             ? (NJS_COLOR *)(words + draw->count * 3)
                             : NULL;
            points.num = draw->count;
            njDrawPolygon2D(&points, draw->count, draw->pri, draw->attr);
            break;
        case PRESENT_TEXTURE:
            njDrawTexture((NJS_TEXTURE_VTX *)words, draw->count, draw->a,
                          (Int)draw->attr);
            break;
        case PRESENT_TEXTURE_MEMLIST:
            njDrawTextureMemList((NJS_TEXTURE_VTX *)words, draw->count, draw->a,
                                 (Int)draw->attr);
            break;
        case PRESENT_POLYGON:
            njDrawPolygon((NJS_POLYGON_VTX *)words, draw->count,
                          (Int)draw->attr);
            break;
        case PRESENT_TEXT:
            text_draw_cells((struct text_cell *)words, draw->count, draw->a,
                            draw->pri, draw->attr);
            break;
        default:
            sprite = draw->sprite;
            sprite.tanim = &draw->frame;
            njDrawSprite2D(&sprite, 0, draw->pri, draw->attr);
            break;
        }
    }
    sprites_kept = TRUE;
}

/* the camera's pose now */
static void pose_get(struct pose *pose)
{
    pose->work = camera_work;
    if (camera_work != NULL) {
        pose->ang = camera_work->ang;
        pose->pos = camera_work->pos;
    }
    pose->eye.x = view.px;
    pose->eye.y = view.py;
    pose->eye.z = view.pz;
}

/* how the camera went from from to to */
static enum went pose_went(const struct pose *from, const struct pose *to)
{
    if (from->work == NULL || from->work != to->work) {
        return WENT_ELSE;
    }
    if (memcmp(&from->ang, &to->ang, sizeof(struct angles)) == 0 &&
        memcmp(&from->pos, &to->pos, sizeof(NJS_POINT3)) == 0) {
        return WENT_STOOD;
    }
    return WENT_MOVED;
}

/* TRUE where the move from from to to is a cut. a NaN cuts, tested via its
 * IEEE-754 bit pattern so -ffast-math cannot delete the check */
static int pose_cut(const struct pose *from, const struct pose *to)
{
    Float x = to->pos.x - from->pos.x;
    Float y = to->pos.y - from->pos.y;
    Float z = to->pos.z - from->pos.z;
    Angle ang_x = angle_difference(from->ang.x, to->ang.x);
    Angle ang_y = angle_difference(from->ang.y, to->ang.y);
    Angle ang_z = angle_difference(from->ang.z, to->ang.z);

    return float_is_nan(x) || float_is_nan(y) || float_is_nan(z) ||
           x > CUT_MOVE || x < -CUT_MOVE || y > CUT_MOVE || y < -CUT_MOVE ||
           z > CUT_MOVE || z < -CUT_MOVE || ang_x > CUT_TURN ||
           ang_x < -CUT_TURN || ang_y > CUT_TURN || ang_y < -CUT_TURN ||
           ang_z > CUT_TURN || ang_z < -CUT_TURN;
}

/* TRUE where Ninja's view is main.c's view and no camera action gives it, so
 * camera_work's pose makes it */
static int camera_viewing(void)
{
    return _nj_view_ == &view && camera_action_state == ACTION_NONE;
}

/* give camera_work the pose halfway between from and to, each angle by its
 * shortest way round. make the view from it as camera.c's camera_apply_view
 * does, but with its eye halfway between from's and to's. the eye so keeps
 * camera_add_offset's shakes. the models' light and the easy draws' light turn
 * with the view */
static void camera_between(const struct pose *from, const struct pose *to)
{
    struct task_work *work = camera_work;
    NJS_MATRIX *top = _nj_current_matrix_ptr_;
    Sint32 depth = _stack_size_;
    NJS_MATRIX base __attribute__((aligned(8)));
    NJS_MATRIX move __attribute__((aligned(8)));
    struct draw_shading shading;

    work->ang.x = from->ang.x + angle_difference(from->ang.x, to->ang.x) / 2;
    work->ang.y = from->ang.y + angle_difference(from->ang.y, to->ang.y) / 2;
    work->ang.z = from->ang.z + angle_difference(from->ang.z, to->ang.z) / 2;
    work->pos.x = (from->pos.x + to->pos.x) * 0.5F;
    work->pos.y = (from->pos.y + to->pos.y) * 0.5F;
    work->pos.z = (from->pos.z + to->pos.z) * 0.5F;
    between = view;
    njRotateViewZAbsolute(&between, work->ang.z);
    njRotateViewXAbsolute(&between, work->ang.x);
    njRotateViewYRelative(&between, work->ang.y);
    between.px = (from->eye.x + to->eye.x) * 0.5F;
    between.py = (from->eye.y + to->eye.y) * 0.5F;
    between.pz = (from->eye.z + to->eye.z) * 0.5F;
    /* njSetView empties the matrix stack, but the pass's draws push above what
     * it held. its depth, top and base so go back under the new view */
    matrix_copy(&base, _nj_base_matrix_ptr_);
    njSetView(&between);
    _stack_size_ = depth;
    _nj_current_matrix_ptr_ = top;
    matrix_copy(_nj_base_matrix_ptr_, &base);
    /* the lights lie in view space, so they turn with the move */
    view_move(&move, &saved.view_matrix);
    draw_get_shading(&shading);
    shading.dir = turned(move, &shading.dir);
    shading.base = turned(move, &shading.base);
    draw_put_shading(&shading);
    *port_easy_light() = turned(move, port_easy_light());
}

/* the TA's intake of the second picture's lists. it is the longer of the last
 * transfer and second_ta */
static Uint32 second_intake(void)
{
    Uint32 ta = kmiIntStatisticData.ta_time;

    return ta > second_ta ? ta : second_ta;
}

/* the 32-byte blocks of the lists Kamui holds for the TA's intake at the flip.
 * vertex_buffer_list is not among them: the game's NOBUF model sends it as the
 * draws write it. present_second takes the TA's intake to grow in step with
 * these blocks. on a host, which has no TA, it returns 0 */
static Uint32 held_blocks(void)
{
    Uint32 bytes = 0;
#ifdef DREAMCAST
    Uint32 list;

    for (list = KM_OPAQUE_POLYGON; list <= KM_PUNCHTHROUGH_POLYGON; list++) {
        if (list != kmiDeviceExtension.vertex_buffer_list) {
            bytes += (Uint32)kmiCurrentVertexBuff[list] -
                     (Uint32)kmiVertexBuff[list];
        }
    }
#endif
    return bytes / 32;
}

/* TRUE where step 1 and the pass fit the second half after a step 0 of step0
 * counts. the shares price step 1 and the pass, and the half holds the TA's
 * intake and SECOND_ROOM too */
static int second_fits(Uint32 step0)
{
    return step0 * (step1_share + pass_share) / WHOLE_SHARE + SECOND_ROOM +
               second_intake() <=
           VSYNC_COUNTS;
}

/* the room a picture takes to draw flats' 2D again, as FIRST_ROOM's comment
 * prices it: FLAT_ROOM an entry, CELL_ROOM a cell of a print besides, and
 * FLAT_ROOM for each of a layer's most past the draws of its span */
static Uint32 flats_price(const struct flats *flats)
{
    const struct flat *draw;
    Uint32 price = flats->count * FLAT_ROOM;

    for (draw = flats->flat; draw < flats->flat + flats->count; draw++) {
        if (draw->kind == PRESENT_TEXT) {
            price += draw->count * CELL_ROOM;
        } else if (draw->kind == FLAT_LAYER && draw->a > draw->count) {
            price += (draw->a - draw->count) * FLAT_ROOM;
        }
    }
    return price;
}

/* the room the pass's tail takes where tail_cost doesn't stand for it */
static Uint32 tail_price(void)
{
    return TAIL_ROOM + (first_draws.count + shadows_count) * SPRITE_ROOM +
           flats_price(&first_flats);
}

/* the room the first picture takes past step 0, for what it will replay */
static Uint32 first_room(void)
{
    return FIRST_ROOM + later_draws.count * SPRITE_ROOM +
           flats_price(&later_flats);
}

/* TRUE where the PVR's render deadlines fit the split. Kamui starts a render
 * only at a vsync: the render running now must end by the middle vsync, where
 * the first picture's starts, and the first picture's own render must end by
 * the frame's last vsync, where the second's starts. the last render's length,
 * as Kamui times it, stands in for the next (first_fits tests whether step 0's
 * replay and TA transfer finish by the middle vsync). Kamui keeps a render's
 * start as TCNT0, which counts down as syTmrGetCount counts up; its complement
 * is the start on syTmrGetCount's clock */
static int pvr_fits(void)
{
    Uint32 started = ~kmiIntStatisticData.render_start;
    Uint32 length = kmiIntStatisticData.render_time;

    if (kmiDeviceExtension.render_busy != 0 &&
        (Sint32)(started + length - _nj_wait_vsync_out_) + RENDER_ROOM >
            VSYNC_COUNTS) {
        return FALSE;
    }
    return length + RENDER_ROOM <= VSYNC_COUNTS;
}

/* TRUE where this frame fits with ENGAGE_ROOM to spare. step 0's tests took
 * the room of the first picture's replay of what the last frame kept. a frame
 * that kept its later 2D and sprites takes the room of their replay too. the
 * frame whose fit would engage the split is such a frame */
static int spares(void)
{
    return spare_fits &&
           (keeping != KEEP_LATER ||
            step0_cost + ENGAGE_ROOM + first_room() + last_ta <= VSYNC_COUNTS);
}

/* show the first picture. it draws the last frame's later sprites and 2D and
 * the overlay over what step 0 drew. the PVR renders it from the middle vsync,
 * a vsync past the frame's start, where step 0's room ends. the flip waits for
 * no vsync. a console's waits until the TA has the lists, so step 1 starts
 * then. a host's waits for nothing. the layers' emits among the 2D, the hud's
 * redraw among them, are game code that runs between two steps, outside the
 * pass, so rand()'s state goes back after the picture, as after the pass */
static void show_first(void)
{
    Uint8 run = timer_stop();
    unsigned long rnext = _rnext;
    Uint32 flip;

    ninja_save();
    draws_replay(&later_draws, FALSE);
    draw_flats(&later_flats, FALSE);
    /* the overlay draws outside pillarbox, as at the frame's end */
    port_pillarbox = FALSE;
    overlay_draw();
    ninja_restore();
    _rnext = rnext;
    /* render and count as njWaitVSync does before its flip */
    kmRender();
    _nj_calc_vertex_ = 0;
    _nj_calc_polygon_ = 0;
    _nj_draw_polygon_ = 0;
    _nj_vsync_count_++;
    flip = syTmrGetCount();
#ifdef DREAMCAST
    owner_flip_on();
#else
    kmFlipFrameBuffer();
#endif
    middle_wait = syTmrGetCount() - flip;
    middle = _nj_wait_vsync_out_ + VSYNC_COUNTS;
    TSTR = run;
}

void present_step(void)
{
    Uint32 now = syTmrGetCount();
    Uint32 room;
    Uint8 run;

    overlay_mark(frame_step == 0 ? MARK_STEP0_END : MARK_LATER_END);
    if (frame_step == 1 && frame_split && step0_cost != 0) {
        step1_share = (now - step1_start) * WHOLE_SHARE / step0_cost;
    }
    if (frame_step != 0) {
        later_end = now;
        return;
    }
    stage_ran = TRUE;
    step0_cost = now - _nj_wait_vsync_out_;
    last_ta = kmiIntStatisticData.ta_time;
    if (end_shown) {
        second_ta = kmiIntStatisticData.ta_time;
        second_blocks = end_blocks;
    }
    /* first_room's walk of the 2D, for the prints' cells and the layers' most,
     * which 30 fps doesn't make, runs with timer 1 stopped. only a frame that
     * may split keeps 2D to walk */
    if (later_flats.count != 0) {
        run = timer_stop();
        room = first_room();
        TSTR = run;
    } else {
        room = first_room();
    }
    first_fits =
        step0_cost + room + kmiIntStatisticData.ta_time <= VSYNC_COUNTS;
    render_fits = pvr_fits();
    spare_fits =
        step0_cost + ENGAGE_ROOM + room + kmiIntStatisticData.ta_time <=
            VSYNC_COUNTS &&
        render_fits && second_fits(step0_cost + ENGAGE_ROOM);
    second_short = first_fits && render_fits && !second_fits(step0_cost);
    bitmap_waits = texture_queue_count != 0;
    frame_split = FALSE;
    keeping = KEEP_NONE;
    first_task = NULL;
    sync_record_models();
    /* a bitmap step 0 queued uploads at the frame's end, as at 30 fps. a frame
     * with one waiting so shows one picture. where the last frame's first
     * picture held, this frame shows its first at the middle vsync. one
     * picture at its end would leave the held one on screen three vsyncs. its
     * pass then stops where the second half runs short */
    if (planned && engaged && later_kept && !lost && !first_flats.full &&
        !first_draws.full && first_fits && render_fits &&
        (second_fits(step0_cost) || holding) &&
        frame_countdown == MIDDLE_AHEAD && draw_off != TRUE && !bitmap_waits) {
        show_first();
        frame_split = TRUE;
    }
    /* step 1's models and sprite_draw_3d sprites draw for the second picture.
     * they draw nothing where it may take a pose between the pictures'. there
     * the last frame's camera moved over its later steps alone, and this
     * frame's stood over step 0 */
    pose_get(&first_pose);
    frame_later_draws =
        frame_split && !(moved_later && camera_viewing() &&
                         pose_went(&start_pose, &first_pose) == WENT_STOOD);
    later_flats.count = later_flats.used = later_flats.full = 0;
    draws_clear(&later_draws);
    shadows_count = 0;
    /* the later steps keep a work only where step 0 armed a task */
    rewinding = frame_split && rewinds_used != 0;
    if (planned) {
        keeping = KEEP_LATER;
        sync_record_models();
    }
    step1_start = syTmrGetCount();
}

void present_second(void)
{
    Uint32 start = syTmrGetCount();
    unsigned long rnext = _rnext;
    int step = frame_step;
    struct pose now;
    enum went first;
    enum went later;
    const Uint32 *mark;
    Uint32 tail;
    Uint32 tail_need;
    Uint32 intake;
    Uint32 grown;
    Uint32 deadline;
    Uint32 end;
    Uint32 share;
    int halfway;
    int i;

    overlay_mark(MARK_PASS_START);
    /* how the camera went over step 0, and over the later steps */
    pose_get(&now);
    first = pose_went(&start_pose, &first_pose);
    later = pose_went(&first_pose, &now);
    start_pose = now;
    moved_later = first == WENT_STOOD && later == WENT_MOVED;
    if (!frame_split) {
        return;
    }
    /* the pass gives the blocks the frame's last step, step - 1, named.
     * where that step named none, an earlier step's give their room back
     * here, after the steps timer 1 times */
    if (founds != NULL && founds_step != step - 1) {
        first_draws.top = founds_top;
        founds = NULL;
    }
    /* the first picture holds where the camera moved over step 0 alone, and
     * where a record didn't fit. a picture that lacks a record would show a
     * draw in one picture alone */
    if ((first == WENT_MOVED && later == WENT_STOOD) || lost) {
        dropped = DROP_HELD;
        return;
    }
    /* the pass must end by deadline, which leaves SECOND_ROOM and the TA's
     * intake before the frame's last vsync. its callbacks must end by
     * pass_end, which leaves room for the tail. the tail is priced at what the
     * last pass that ended took for it, within SETTLE_FRAMES. where none did,
     * tail_price prices it */
    tail_need = tail_age < SETTLE_FRAMES ? tail_cost : tail_price();
    intake = second_intake();
    deadline = middle + VSYNC_COUNTS - SECOND_ROOM - intake;
    pass_end = deadline - tail_need;
    /* where frame_later_draws is FALSE, a camera that moved over the later
     * steps takes the pose halfway. a cut keeps the last step's view */
    halfway = !frame_later_draws && later == WENT_MOVED && camera_viewing() &&
              !pose_cut(&first_pose, &now);
    /* the pass draws as SEGA's pause does, at frame_step 0, where the draws'
     * tests let them draw */
    frame_redrawing = TRUE;
    present_record_models = FALSE;
    frame_step = 0;
    ninja_save();
    if (halfway) {
        camera_between(&first_pose, &now);
    }
    /* each callback finds a block a step named as that step found it. the
     * frame's last bytes go back ahead of the tail, whether or not the pass
     * stopped */
    if (founds != NULL) {
        founds_put(TRUE);
    }
    task_draw_all();
    if (founds != NULL) {
        founds_put(FALSE);
    }
    tail = syTmrGetCount();
    if (!pass_stop(0)) {
        /* step 1's shadows, but those of a task whose callback drew one */
        for (i = 0; i < shadows_count; i++) {
            mark = shadows[i].task != NULL ? marks_find(shadows[i].task) : NULL;
            if (mark == NULL || !(*mark & DREW_SHADOW)) {
                shadow_draw_placed(&shadows[i].place);
            }
        }
        draws_replay(&first_draws, TRUE);
        particle_draw_all();
        draw_flats(&first_flats, TRUE);
    }
    ninja_restore();
    if (halfway) {
        camera_work->ang = now.ang;
        camera_work->pos = now.pos;
    }
    frame_step = step;
    _rnext = rnext;
    frame_redrawing = FALSE;
    sync_record_models();
    end = syTmrGetCount();
    overlay_mark(MARK_PASS_END);
    pass_cost = end - start;
    if (stopped) {
        /* a stopped pass is measured as though its callbacks ran to stopped_at
         * and its tail followed */
        end = stopped_at + tail_need;
    } else {
        tail_cost = end - tail;
        tail_age = 0;
    }
    if (step0_cost != 0) {
        share = (end - start) * WHOLE_SHARE / step0_cost;
        if (!stopped || share > pass_share) {
            pass_share = share;
        }
        shares_age = 0;
    }
    /* the TA takes the pass's lists at the rate it took the last end picture's
     * blocks. where that intake passes the one deadline left room for,
     * deadline comes in by the excess */
    if (second_blocks != 0) {
        grown = held_blocks() * second_ta / second_blocks;
        if (grown > intake) {
            deadline -= grown - intake;
        }
    }
    /* the first picture holds too where the pass stopped or a record it needs
     * didn't fit. it holds where the tail ended past deadline, since the
     * picture could show a vsync late */
    if (stopped || (Sint32)(end - deadline) > 0) {
        dropped = DROP_TIME;
    } else if (lost) {
        dropped = DROP_HELD;
    }
}

/* the hud's layer: the stage loop's draw as shipped, and its redraw with that
 * draw in another picture */
LINKED_LAST(hud_emit)
static void hud_emit(enum present_picture picture, Uint32 value)
{
    (void)value;
    if (picture == PICTURE_SHIPPED) {
        hud.draw();
    } else {
        hud.redraw(hud.draw);
    }
}

/* the most 2D draws the stage loops' hud makes, the hud's most: an action
 * stage's hud_draw_both draws a label, three digits of rings, a head, two
 * digits of lives and eight of the time, all by njDrawSprite2D. a board's
 * draws 13, and a field's hud_draw 7 */
#define HUD_MOST 15

/* the stage loops call it outside every task's step, so the hud's layer has
 * no owner. its marker and its 2D go to later_flats as any later 2D does,
 * and take no entry of marks */
void present_hud(void (*draw)(void), void (*redraw)(void (*draw)(void)))
{
    hud.draw = draw;
    hud.redraw = redraw;
    present_layer(hud_emit, 0, HUD_MOST);
}

/* TRUE where code lies in 1ST_READ.BIN's code, which no module's unload
 * takes. tools/ld.py's script starts that code at _startof_P, and .rodata at
 * _startof_C, past the last code. a host's game links each module's code
 * into its own program, which keeps it all. engine/tests/present.c gives
 * RESIDENT of its own */
#ifndef RESIDENT
#ifdef DREAMCAST
extern const Uint8 _startof_P[], _startof_C[];
#define RESIDENT(code)                                                         \
    ((Uint32)(code) - (Uint32)_startof_P <                                     \
     (Uint32)_startof_C - (Uint32)_startof_P)
#else
#define RESIDENT(code) TRUE
#endif
#endif

/* the frame keeps a layer's marker where it keeps records, outside the pass:
 * in first_flats up to step 0's end, and in later_flats after it, where the
 * frame splits. it keeps none between present_untimed's begin and end on a
 * split frame's step 1. 2D drawn there is the second picture's own, as
 * present_sprite says, and no first picture replays it: a marker would have
 * the next first picture draw the layer again over step 0's own draw. nor
 * does it keep one for a layer with no owner whose emit lies outside
 * 1ST_READ.BIN's code, in a module: no task's death would retire that marker
 * as the module unloads, and a picture could then call code no longer there.
 * its 2D goes as any 2D does, as at 30 fps. keep_flat enters the marker as it
 * enters a 2D draw, with no words, and the 2D the shipped draw makes follows
 * it in the same store. a marker that finds no room fills the store, which
 * holds the split off. the marker keeps most as its a, which first_room and
 * tail_price read. timer 1 stops across the marker's keep and its count, as
 * it does across a 2D draw's keep */
LINKED_LAST(present_layer)
void present_layer(void (*emit)(enum present_picture picture, Uint32 value),
                   Uint32 value, Int most)
{
    struct flats *flats = keeping == KEEP_FIRST ? &first_flats : &later_flats;
    struct flat *mark = NULL;
    int at = flats->count;
    Uint8 run;

    if (keeping != KEEP_NONE && !frame_redrawing && untimed_depth == 0 &&
        (keeping == KEEP_FIRST || frame_split) &&
        (present_task != NULL || RESIDENT(emit))) {
        run = timer_stop();
        keep_flat(flats, FLAT_LAYER, &value, 0, most, 0.0F, 0);
        if (flats->count != at) {
            mark = &flats->flat[at];
            mark->layer.emit = emit;
            mark->layer.value = value;
        }
        TSTR = run;
    }
    emit(PICTURE_SHIPPED, value);
    if (mark != NULL) {
        run = timer_stop();
        mark->count = flats->count - at - 1;
        TSTR = run;
    }
}

/* the first store, in present_store's order, that ran out this frame, or
 * STORES where none did */
static int store_out(void)
{
    return first_draws.full                       ? STORE_DRAWS
           : later_draws.full                     ? STORE_SPRITES
           : first_flats.full || later_flats.full ? STORE_FLATS
           : lost != 0                            ? lost
                                                  : STORES;
}

enum present_shown present_shown(int late)
{
    /* a store ran out as the split ended, or in this frame */
    int ran_out =
        !records_fit || (keeping == KEEP_LATER && store_out() != STORES);

    if (!port_split_wanted || !stage_ran) {
        return SHOWN_UNWANTED;
    }
    /* a frame held for more than one reason takes the first named here. a pass
     * that stops drops its picture, but counts as stopped. a store that ran
     * out holds the split off, so it counts ahead of a test of time. pvr_fits
     * counts step 0's time too, so a step 0 past its half counts as HELD_FIRST,
     * ahead of the PVR */
    return frame_split && !dropped   ? SHOWN_BOTH
           : late != 0               ? HELD_LATE
           : stopped                 ? HELD_STOPPED
           : dropped                 ? HELD_DROPPED
           : ran_out                 ? HELD_FULL
           : !first_fits             ? HELD_FIRST
           : !render_fits            ? HELD_PVR
           : second_short            ? HELD_SECOND
           : engaged && bitmap_waits ? HELD_BITMAP
           : !engaged && !spares()   ? HELD_SPARE
                                     : HELD_NONE;
}

/* the percent of most that count takes, or 100 where its store ran out */
static Uint32 full(int count, int most, int out)
{
    return out ? 100 : count * 100 / most;
}

/* the larger percent of their room that flats' draws or their words take. it
 * is 100 where a draw didn't fit */
static Uint32 flats_full(const struct flats *flats)
{
    Uint32 draws = full(flats->count, FLATS_MOST, flats->full);
    Uint32 words = full(flats->used, FLAT_WORDS, flats->full);

    return draws > words ? draws : words;
}

/* the larger percent of their room that list's draws or its store's bytes
 * take. it is 100 where a draw didn't fit */
static Uint32 held_full(const struct draws *list)
{
    Uint32 bytes = list->most * HELD_BYTES;
    Uint32 draws = full(list->count, list->most, list->full);
    Uint32 used =
        full(list->count * HELD_UNIT + bytes - list->top, bytes, list->full);

    return draws > used ? draws : used;
}

int present_figures(struct present_figures *figures)
{
    Uint32 first;
    Uint32 later;

    if (!stage_ran) {
        return FALSE;
    }
    figures->step0 = step0_cost;
    figures->later_end = later_end;
    figures->pass = pass_cost;
    figures->ta = last_ta;
    figures->out = records_fit ? STORES : held_store;
    /* a block present_found found no room for gives STORE_DRAWS as full,
     * though it holds no split off */
    figures->full[STORE_DRAWS] =
        founds_lost != 0 ? 100 : held_full(&first_draws);
    figures->unfound = founds_lost;
    figures->full[STORE_SPRITES] = held_full(&later_draws);
    first = flats_full(&first_flats);
    later = flats_full(&later_flats);
    figures->full[STORE_FLATS] = first > later ? first : later;
    figures->full[STORE_MARKS] =
        full(marks_used, MARKS_MOST, lost == STORE_MARKS);
    figures->full[STORE_SHAPES] =
        full(shapes_most, SHAPES_KEPT, lost == STORE_SHAPES);
    figures->full[STORE_SHADOWS] =
        full(shadows_count, SHADOWS_MOST, lost == STORE_SHADOWS);
    figures->full[STORE_REWINDS] =
        full(rewinds_used, REWIND_MOST, rewinds_full);
    return TRUE;
}

int present_hold(void)
{
    if (!holding) {
        return FALSE;
    }
    /* the queue uploads once a frame, as at 30 fps. the flip would wait out
     * the frame's first vsync, and a host's waits for none */
    bitmap_flush_queue();
#ifdef DREAMCAST
    while (frame_countdown == frame_interval) {
    }
#endif
    return TRUE;
}

Uint32 present_idle(void)
{
    return middle_wait;
}

void present_end(int late)
{
    int want = port_split_wanted;
    int kept;
    int missed;
    int fits;

    later_kept =
        keeping == KEEP_LATER && !later_flats.full && !later_draws.full;
    kept = later_kept && !lost && !first_flats.full && !first_draws.full;
    if (keeping == KEEP_LATER && engaged) {
        records_fit = kept;
        held_store = store_out();
    }
    /* a frame missed where it ran late, where its pacing held it to one
     * picture for time, or where its second picture dropped for time. the
     * next frame still shows its first picture where the shares hold the
     * second half too short, as after any held frame, so a pass that stops
     * frame after frame ends the split as a run of late frames does. a
     * picture dropped where the camera moved over step 0 alone, or where a
     * store ran out, is no miss: the store's hold takes the latter */
    missed = late != 0 || dropped == DROP_TIME ||
             (!frame_split &&
              !(first_fits && render_fits && second_fits(step0_cost)));
    if (!engaged && !records_fit && refit_wait > 0 && --refit_wait == 0) {
        records_fit = TRUE;
    }
    fits = stage_ran && !missed && records_fit &&
           (keeping != KEEP_LATER || kept) && spares();
    /* the tasks step 0's steps named are the next frame's candidates. they
     * turn over here, past the steps timer 1 times for SEGA's extra step */
    if (keeping == KEEP_LATER) {
        memcpy(candidates, named, sizeof(candidates));
        memset(named, 0, sizeof(named));
    }
    keeping = KEEP_NONE;
    sync_record_models();
    holding = dropped;
    dropped = DROP_NONE;
    if (!stage_ran) {
        frame_split = frame_later_draws = FALSE;
    }
    if (!want || !stage_ran) {
        engaged = fit_run = 0;
        calm = SETTLE_FRAMES;
        records_fit = TRUE;
        refit_wait = refit_calm = 0;
        refit_next = REFIT_FRAMES;
        step1_share = STEP1_SHARE;
        pass_share = PASS_SHARE;
        shares_age = 0;
        tail_age = SETTLE_FRAMES;
    } else if (engaged && !records_fit) {
        engaged = FALSE;
        refit_wait = refit_next;
        refit_next = refit_next * 2 < REFIT_MOST ? refit_next * 2 : REFIT_MOST;
        refit_calm = 0;
    } else if (engaged && missed) {
        if (calm < SETTLE_FRAMES) {
            engaged = FALSE;
        }
        calm = 0;
    } else if (engaged) {
        if (calm < SETTLE_FRAMES) {
            calm++;
        }
    } else if (fits) {
        if (++fit_run >= ENGAGE_FRAMES) {
            engaged = TRUE;
            fit_run = 0;
        }
    } else {
        fit_run = 0;
    }
    if (engaged && ++refit_calm >= REFIT_MOST) {
        refit_calm = 0;
        refit_next = REFIT_FRAMES;
    }
    if (++shares_age == SETTLE_FRAMES) {
        shares_age = 0;
        if (step1_share > STEP1_SHARE) {
            step1_share = (step1_share + STEP1_SHARE) / 2;
        }
        if (pass_share > PASS_SHARE) {
            pass_share = (pass_share + PASS_SHARE) / 2;
        }
    }
    if (tail_age < SETTLE_FRAMES) {
        tail_age++;
    }
    end_shown = !holding;
    planned = want && (engaged || fit_run == ENGAGE_FRAMES - 1);
    sprites_kept = TRUE;
    overlay_draw();
    end_blocks = want ? held_blocks() : 0;
    first_flats.count = first_flats.used = first_flats.full = 0;
    draws_clear(&first_draws);
    welded = NULL;
    founds = NULL;
    founds_lost = 0;
    lost = shapes_most = 0;
    middle_wait = pass_cost = 0;
    if (marks_used != 0) {
        memset(marks, 0, sizeof(marks));
        marks_used = 0;
    }
    first_task = NULL;
    rewinding = FALSE;
    watching = NULL;
    if (rewinds_used != 0) {
        memset(rewind_tasks, 0, sizeof(rewind_tasks));
        memset(armed, 0, sizeof(armed));
        rewinds_used = 0;
        rewinds_full = FALSE;
        rewound = NULL;
        reads_used = 0;
    }
    stage_ran = first_fits = spare_fits = render_fits = stopped = FALSE;
    if (planned) {
        keeping = KEEP_FIRST;
    }
    sync_record_models();
}
#endif
