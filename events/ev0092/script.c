/* EV0092, Knuckles' story: Knuckles follows E-102 through the jungle */
#include <ninja.h>

#include "ev0092/script.h"
#include "event/event.h"
#include "event/play.h"
#include "player/e102.h"
#include "player/textures.h"
#include "shared/fade.h"
#include "sound/stream.h"
#if REGION > REGION_JAPAN
#include "system/language.h"
#endif
#include "system/task.h"
#include "system/texture.h"

#define TEXT_1_LENGTH 11
#define TEXT_2_LENGTH 25
#define TEXT_3_LENGTH 1
#define TEXT_4_LENGTH 2
#if REGION > REGION_JAPAN
#define TEXT_5_LENGTH 27
#define TEXT_6_LENGTH 27
#define TEXT_7_LENGTH 31
#define TEXT_8_LENGTH 31
#define TEXT_9_LENGTH 26
#define TEXT_10_LENGTH 30
#define TEXT_11_LENGTH 36
#define TEXT_12_LENGTH 27
#endif
#include "ev0092/script/text.inc"

extern NJS_ACTION knuckles_stand_action;
extern NJS_ACTION knuckles_walk_action;
extern NJS_ACTION e102_stand_action;
extern NJS_ACTION e102_walk_action;

#if REGION > REGION_JAPAN
/* the event's messages in each language of text_language */
static const char *ev0092_japanese_messages[2] = {TEXT_1, TEXT_2};
static const char *ev0092_english_messages[2] = {TEXT_5, TEXT_6};
static const char *ev0092_french_messages[2] = {TEXT_7, TEXT_8};
static const char *ev0092_spanish_messages[2] = {TEXT_9, TEXT_10};
static const char *ev0092_german_messages[2] = {TEXT_11, TEXT_12};
static const char **ev0092_messages[TEXT_LANGUAGES] = {
    ev0092_japanese_messages, ev0092_english_messages, ev0092_french_messages,
    ev0092_spanish_messages, ev0092_german_messages};

#endif
struct texture_pvm ev0092_textures[] = {
    {"E102", &e102_texlist},
    {NULL, NULL},
};

/* the black fade that ends the event */
static struct task *ev0092_fade = NULL;

#if REGION <= REGION_JAPAN
void ev0092_script(int phase)
{
    switch (phase) {
    case EVENT_LOAD:
        break;
    case EVENT_PLAY:
        event_reset_player(0);
        event_camera_take();
        event_pads_off();
        event_take_control();
        stream_request_music(MUSIC_THEE102);
        event_create_player(2, e102_step, -108.464F, 0.0F, -1699.866F, 0xffef,
                            0x33c1, 0);
        event_wait(1);
        event_play_action(event_get_player(2), &e102_stand_action,
                          &e102_texlist, 1.0F, EVENT_REPEAT, 0);
        event_set_pos(event_get_player(0), -367.72F, 0.0F, -1676.064F);
        event_set_ang(event_get_player(0), 0xffe2, 0x5ed4, 0x001d);
        event_play_action(event_get_player(0), &knuckles_stand_action,
                          &knuckles_texlist, 0.5F, EVENT_REPEAT, 0);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 0, -380.139F, 7.588F,
                             -1679.489F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0xf800, 0xbeac, 0);
        event_camera_set_pos(EVENT_EASE_LINEAR, 200, -378.178F, 7.198F,
                             -1679.425F);
        event_wait(60);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 0, -84.848F, 15.529F,
                             -1713.205F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0xf800, 0x52ac, 0);
        event_run_to_speed(event_get_player(2), 64.163F, -0.44F, -1688.433F,
                           0.2F, 0.2F);
        event_play_action(event_get_player(2), &e102_walk_action, &e102_texlist,
                          1.0F, EVENT_REPEAT, 0);
        event_wait(120);
        event_run_clear(event_get_player(2));
        event_wait(1);
        event_set_pos(event_get_player(2), 64.163F, -0.44F, -1608.433F);
        event_set_ang(event_get_player(2), 0, 0x8000, 0);
        event_wait(1);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 0, 66.853F, 20.636F,
                             -1565.666F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0xfc00, 0, 0);
        event_run_to_speed(event_get_player(2), 71.588F, -0.572F, -1761.806F,
                           0.2F, 0.2F);
        event_wait(60);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 0, -380.139F, 7.588F,
                             -1599.489F);
        event_camera_look_at_task(EVENT_EASE_SMOOTH, 0, event_get_player(0),
                                  0.0F, 5.0F, 0.0F, 0);
        event_kill_player(2);
        event_clear_motions(event_get_player(0));
        event_play_action(event_get_player(0), &knuckles_walk_action,
                          &knuckles_texlist, 0.8F, EVENT_REPEAT, 0);
        event_run_to_speed(event_get_player(0), -298.549F, -0.461F, -1725.037F,
                           0.5F, 0.5F);
        event_wait(60);
        event_camera_look_clear();
        event_camera_set_pos(EVENT_EASE_SMOOTH, 0, 35.901F, 6.466F, -1605.867F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0, 0xfaac, 0);
        event_set_pos(event_get_player(0), 0.897F, -0.38F, -1587.124F);
        event_set_ang(event_get_player(0), 0xffee, 0x658b, 0xfffd);
        event_wait(1);
        event_run_to_speed(event_get_player(0), 35.269F, -0.451F, -1619.898F,
                           0.7F, 0.7F);
        event_wait(1);
        event_run_wait(event_get_player(0));
        event_clear_motions(event_get_player(0));
        event_play_action(event_get_player(0), &knuckles_stand_action,
                          &knuckles_texlist, 0.8F, EVENT_REPEAT, 0);
        event_talk_start(event_get_player(0), TEXT_3);
        event_voice_play(1627);
        event_message_show(TEXT_1);
        event_wait(1);
        event_voice_wait();
        event_talk_stop(event_get_player(0));
        event_talk_start(event_get_player(0), TEXT_4);
        event_voice_play(1628);
        event_message_show(TEXT_2);
        event_wait(1);
        event_voice_wait();
        event_message_close();
        event_clear_motions(event_get_player(0));
        event_play_action(event_get_player(0), &knuckles_walk_action,
                          &knuckles_texlist, 0.8F, EVENT_REPEAT, 0);
        event_run_to_speed(event_get_player(0), 71.588F, -0.572F, -1761.806F,
                           0.2F, 0.2F);
        ev0092_fade = event_fade_create(1.0F / 60.0F, 0.0F, 0.0F, 0.0F, 0.0F);
        event_wait(90);
        break;
    case EVENT_END:
        event_kill_player(2);
        event_reset_player(0);
        EVENT_KILL(ev0092_fade);
        event_camera_release();
        event_pads_on();
        break;
    case EVENT_UNLOAD:
        break;
    }
}
#else
void ev0092_script(int phase)
{
    /* @hack redundant: a discarded read of the messages' table, which SHC 5.1
     * counts when it deals registers; without it, the code runs 4 bytes long
     * and 265 of 738 words differ */
    (void)ev0092_messages[text_language];
    switch (phase) {
    case EVENT_LOAD:
        break;
    case EVENT_PLAY:
        event_reset_player(0);
        event_camera_take();
        event_pads_off();
        event_take_control();
        stream_request_music(MUSIC_THEE102);
        event_create_player(2, e102_step, -108.464F, 0.0F, -1699.866F, 0xffef,
                            0x33c1, 0);
        event_wait(1);
        event_play_action(event_get_player(2), &e102_stand_action,
                          &e102_texlist, 1.0F, EVENT_REPEAT, 0);
        event_set_pos(event_get_player(0), -367.72F, 0.0F, -1676.064F);
        event_set_ang(event_get_player(0), 0xffe2, 0x5ed4, 0x001d);
        event_play_action(event_get_player(0), &knuckles_stand_action,
                          &knuckles_texlist, 0.5F, EVENT_REPEAT, 0);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 0, -380.139F, 7.588F,
                             -1679.489F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0xf800, 0xbeac, 0);
        event_camera_set_pos(EVENT_EASE_LINEAR, 200, -378.178F, 7.198F,
                             -1679.425F);
        event_wait(60);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 0, -84.848F, 15.529F,
                             -1713.205F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0xf800, 0x52ac, 0);
        event_run_to_speed(event_get_player(2), 64.163F, -0.44F, -1688.433F,
                           0.2F, 0.2F);
        event_play_action(event_get_player(2), &e102_walk_action, &e102_texlist,
                          1.0F, EVENT_REPEAT, 0);
        event_wait(120);
        event_run_clear(event_get_player(2));
        event_wait(1);
        event_set_pos(event_get_player(2), 64.163F, -0.44F, -1608.433F);
        event_set_ang(event_get_player(2), 0, 0x8000, 0);
        event_wait(1);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 0, 66.853F, 20.636F,
                             -1565.666F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0xfc00, 0, 0);
        event_run_to_speed(event_get_player(2), 71.588F, -0.572F, -1761.806F,
                           0.2F, 0.2F);
        event_wait(60);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 0, -380.139F, 7.588F,
                             -1599.489F);
        event_camera_look_at_task(EVENT_EASE_SMOOTH, 0, event_get_player(0),
                                  0.0F, 5.0F, 0.0F, 0);
        event_kill_player(2);
        event_clear_motions(event_get_player(0));
        event_play_action(event_get_player(0), &knuckles_walk_action,
                          &knuckles_texlist, 0.8F, EVENT_REPEAT, 0);
        event_run_to_speed(event_get_player(0), -298.549F, -0.461F, -1725.037F,
                           0.5F, 0.5F);
        /* @hack redundant: the wait again, never run, which has SHC 5.1 load
         * event_camera_set_pos's address into R11 at 0x0cb800f8, as the image
         * does; without it, 117 of 738 words differ */
        if (0) {
            event_wait(60);
        }
        event_wait(60);
        event_camera_look_clear();
        event_camera_set_pos(EVENT_EASE_SMOOTH, 0, 35.901F, 6.466F, -1605.867F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0, 0xfaac, 0);
        event_set_pos(event_get_player(0), 0.897F, -0.38F, -1587.124F);
        event_set_ang(event_get_player(0), 0xffee, 0x658b, 0xfffd);
        event_wait(1);
        event_run_to_speed(event_get_player(0), 35.269F, -0.451F, -1619.898F,
                           0.7F, 0.7F);
        event_wait(1);
        event_run_wait(event_get_player(0));
        event_clear_motions(event_get_player(0));
        event_play_action(event_get_player(0), &knuckles_stand_action,
                          &knuckles_texlist, 0.8F, EVENT_REPEAT, 0);
        event_talk_start(event_get_player(0), TEXT_3);
        event_voice_play(1124);
        event_message_show(ev0092_messages[text_language][0]);
        event_wait(1);
        event_voice_wait();
        event_talk_stop(event_get_player(0));
        event_talk_start(event_get_player(0), TEXT_4);
        event_voice_play(1125);
        /* @hack redundant: a call of event_play_action that never runs, which
         * SHC 5.1 counts when it deals registers; without it, 340 of 738 words
         * differ */
        if (0) {
            event_play_action(event_get_player(2), &e102_stand_action,
                              &e102_texlist, 1.0F, EVENT_REPEAT, 0);
        }
        event_message_show(ev0092_messages[text_language][1]);
        event_wait(1);
        event_voice_wait();
        event_message_close();
        event_clear_motions(event_get_player(0));
        event_play_action(event_get_player(0), &knuckles_walk_action,
                          &knuckles_texlist, 0.8F, EVENT_REPEAT, 0);
        event_run_to_speed(event_get_player(0), 71.588F, -0.572F, -1761.806F,
                           0.2F, 0.2F);
        ev0092_fade = event_fade_create(1.0F / 60.0F, 0.0F, 0.0F, 0.0F, 0.0F);
        event_wait(90);
        break;
    case EVENT_END:
        event_kill_player(2);
        event_reset_player(0);
        EVENT_KILL(ev0092_fade);
        event_camera_release();
        event_pads_on();
        break;
    case EVENT_UNLOAD:
        break;
    }
}
#endif
