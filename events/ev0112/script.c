/* EV0112, Tails' story: the Egg Carrier has changed shape, and Eggman dares
 * Sonic to get through the Sky Deck */
#include <ninja.h>

#include "ev0112/script.h"
#include "event/event.h"
#include "event/play.h"
#include "player/sonic.h"
#include "player/textures.h"
#include "sound/stream.h"
#if REGION > REGION_JAPAN
#include "system/language.h"
#endif
#include "system/texture.h"

#define TEXT_1_LENGTH 50
#define TEXT_2_LENGTH 48
#define TEXT_3_LENGTH 13
#define TEXT_4_LENGTH 52
#define TEXT_5_LENGTH 68
#define TEXT_6_LENGTH 43
#define TEXT_7_LENGTH 19
#define TEXT_8_LENGTH 53
#if REGION <= REGION_JAPAN
#define TEXT_9_LENGTH 6
#else
#define TEXT_9_LENGTH 51
#endif
#define TEXT_10_LENGTH 1
#define TEXT_11_LENGTH 4
#define TEXT_12_LENGTH 4
#define TEXT_13_LENGTH 4
#define TEXT_14_LENGTH 1
#define TEXT_15_LENGTH 1
#if REGION > REGION_JAPAN
#define TEXT_16_LENGTH 5
#define TEXT_17_LENGTH 3
#define TEXT_18_LENGTH 41
#define TEXT_19_LENGTH 40
#define TEXT_20_LENGTH 64
#define TEXT_21_LENGTH 42
#define TEXT_22_LENGTH 33
#define TEXT_23_LENGTH 28
#define TEXT_24_LENGTH 26
#define TEXT_25_LENGTH 38
#define TEXT_26_LENGTH 41
#define TEXT_27_LENGTH 46
#define TEXT_28_LENGTH 37
#define TEXT_29_LENGTH 41
#define TEXT_30_LENGTH 50
#define TEXT_31_LENGTH 34
#define TEXT_32_LENGTH 23
#define TEXT_33_LENGTH 35
#define TEXT_34_LENGTH 33
#define TEXT_35_LENGTH 51
#define TEXT_36_LENGTH 39
#define TEXT_37_LENGTH 28
#define TEXT_38_LENGTH 63
#define TEXT_39_LENGTH 47
#define TEXT_40_LENGTH 31
#define TEXT_41_LENGTH 25
#define TEXT_42_LENGTH 28
#define TEXT_43_LENGTH 40
#define TEXT_44_LENGTH 55
#define TEXT_45_LENGTH 35
#define TEXT_46_LENGTH 36
#define TEXT_47_LENGTH 52
#define TEXT_48_LENGTH 36
#define TEXT_49_LENGTH 38
#define TEXT_50_LENGTH 34
#define TEXT_51_LENGTH 33
#define TEXT_52_LENGTH 32
#endif
#include "ev0112/script/text.inc"

extern NJS_ACTION sonic_stand_action;
extern NJS_ACTION sonic_jump_land_action;
extern NJS_ACTION tails_stand_action;

extern NJS_ACTION ev0112_sonic_action_0;
extern NJS_ACTION ev0112_sonic_action_1;
extern NJS_ACTION ev0112_tails_action;

#if REGION > REGION_JAPAN
/* the event's messages in each language of text_language */
static const char *ev0112_japanese_messages[9] = {
    TEXT_1, TEXT_2, TEXT_3, TEXT_4, TEXT_5, NULL, TEXT_6, TEXT_7, TEXT_8};
static const char *ev0112_english_messages[9] = {TEXT_9,  TEXT_18, TEXT_19,
                                                 TEXT_20, TEXT_21, TEXT_22,
                                                 TEXT_23, TEXT_24, TEXT_25};
static const char *ev0112_french_messages[9] = {TEXT_26, TEXT_27, TEXT_28,
                                                TEXT_29, TEXT_30, TEXT_31,
                                                TEXT_32, TEXT_33, TEXT_34};
static const char *ev0112_spanish_messages[9] = {TEXT_35, TEXT_36, TEXT_37,
                                                 TEXT_38, TEXT_39, TEXT_40,
                                                 TEXT_41, TEXT_42, TEXT_43};
static const char *ev0112_german_messages[9] = {TEXT_44, TEXT_45, TEXT_46,
                                                TEXT_47, TEXT_48, TEXT_49,
                                                TEXT_50, TEXT_51, TEXT_52};
static const char **ev0112_messages[TEXT_LANGUAGES] = {
    ev0112_japanese_messages, ev0112_english_messages, ev0112_french_messages,
    ev0112_spanish_messages, ev0112_german_messages};

#endif
struct texture_pvm ev0112_textures[] = {{NULL, NULL}};

#if REGION <= REGION_JAPAN
void ev0112_script(int phase)
{
    switch (phase) {
    case EVENT_LOAD:
        break;
    case EVENT_PLAY:
        event_take_control();
        event_wait(4);
        event_reset_player(0);
        event_camera_take();
        event_pads_off();
        event_create_player(2, sonic_step, 6.56F, 659.17F, 40.52F, 0, 0, 0);
        stream_request_music(MUSIC_EGCARER1);
        event_set_pos(event_get_player(0), -3.11F, 659.2F, 29.84F);
        event_set_ang(event_get_player(0), 0, 0, 0);
        event_wait(1);
        event_play_action(event_get_player(2), &sonic_stand_action,
                          &sonic_texlist, 1.0F, EVENT_REPEAT, 0);
        event_look_at(event_get_player(2), 6.56F, 700.17F, 50.52F);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 0, -3.17F, 661.82F, 37.33F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0x13d7, 0x0296, 0x002f);
        event_talk_start(event_get_player(0), TEXT_9);
        event_voice_play(2067);
        event_message_show(TEXT_1);
        event_wait(60);
        event_look_at(event_get_player(0), 6.56F, 659.17F, 40.52F);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 90, 2.18F, 661.09F, 59.3F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 90, 0x0ed7, 0x0296, 0x002f);
        event_look_at_task(event_get_player(2), event_get_player(0), 0.0F, 3.0F,
                           0.0F);
        event_wait(60);
        event_talk_start(event_get_player(2), TEXT_10);
        event_wait(60);
        event_look_at(event_get_player(2), 6.56F, 700.17F, 50.52F);
        event_talk_start(event_get_player(2), TEXT_11);
        event_voice_play(2068);
        event_message_wait(60, TEXT_2);
        event_voice_wait();
        event_talk_stop(event_get_player(2));
        event_talk_start(event_get_player(0), TEXT_12);
        event_voice_play(2069);
        event_message_wait(60, TEXT_3);
        event_talk_stop(event_get_player(0));
        event_camera_set_pos(EVENT_EASE_SMOOTH, 0, -287.82F, 527.06F, -2888.0F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0xff4c, 0x88ec, 0x0d00);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 180, 318.11F, 937.39F,
                             -887.25F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 180, 0xff4c, 0x88ec, 0x0d00);
        event_voice_play(2070);
        event_message_wait(60, TEXT_4);
        event_voice_play(2071);
        event_message_wait(60, TEXT_5);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 0, 318.11F, 937.39F, -887.25F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0xff4c, 0x88ec, 0x0d00);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 240, -521.0F, 887.57F,
                             -554.83F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 240, 0xff4c, 0x88ec, 0);
        event_voice_play(2072);
        event_message_wait(60, TEXT_6);
        event_voice_play(2073);
        event_message_wait(60, TEXT_7);
        event_look_clear(event_get_player(0));
        event_camera_set_pos(EVENT_EASE_SMOOTH, 0, 2.18F, 661.09F, 59.3F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0x0ed7, 0x0296, 0x002f);
        event_play_action(event_get_player(0), &ev0112_tails_action,
                          &tails_texlist, 1.0F, EVENT_REPEAT, 0);
        event_wait(30);
        event_play_action(event_get_player(0), &tails_stand_action,
                          &tails_texlist, 1.0F, EVENT_REPEAT, 15);
        event_talk_start(event_get_player(2), TEXT_13);
        event_voice_play(2074);
        event_message_show(TEXT_8);
        event_look_clear(event_get_player(2));
        event_play_action(event_get_player(2), &ev0112_sonic_action_0,
                          &sonic_texlist, 0.5F, 0, 16);
        event_play_action(event_get_player(2), &ev0112_sonic_action_1,
                          &sonic_texlist, 1.0F, 0, 16);
        event_play_action(event_get_player(2), &sonic_jump_land_action,
                          &sonic_texlist, 1.0F, EVENT_REPEAT, 8);
        event_wait(30);
        event_look_at_task(event_get_player(0), event_get_player(2), 0.0F, 3.0F,
                           0.0F);
        event_talk_start(event_get_player(0), TEXT_14);
        event_wait(60);
        event_look_clear(event_get_player(0));
        event_talk_start(event_get_player(0), TEXT_15);
        event_camera_set_pos(EVENT_EASE_LINEAR, 70, -8.9F, 660.7F, 20.77F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 70, 0x0ed7, 0x8896, 0x002f);
        event_voice_wait();
        event_clear_motions(event_get_player(2));
        event_talk_stop(event_get_player(2));
        event_look_at(event_get_player(2), 6.56F, 700.17F, 50.52F);
        event_message_close();
        event_wait(50);
        /* @hack redundant: a wait that never runs. SHC writes no code for it,
         * but counts its 0x296, the y angle of three event_camera_set_ang
         * calls, when it allocates registers. the 0x296 keeps
         * event_camera_set_pos's address in R10, event_camera_set_ang's in R11
         * and event_voice_play's in R12 (0x0cb800e0, 0x0cb800fa, 0x0cb80110).
         * it also keeps 6.56F in FR15 and 1.0F in FR14 (0x0cb80064,
         * 0x0cb800b6). event_wait(1) in its place builds as no wait does.
         * without it, the three addresses rotate, the two floats trade, and 39
         * of 536 words differ */
        if (0) {
            event_wait(0x296);
        }
        break;
    case EVENT_END:
        event_reset_player(0);
        event_kill_player(2);
        event_camera_release();
        event_pads_on();
        break;
    case EVENT_UNLOAD:
        break;
    }
}
#else
void ev0112_script(int phase)
{
    /* @hack redundant: event_pads_on read and dropped. SHC 5.1 then deals more
     * of the callee-saved registers as US's build does. without it, 318 of 838
     * words differ */
    (void)event_pads_on;
    switch (phase) {
    case EVENT_LOAD:
        break;
    case EVENT_PLAY:
        event_take_control();
        event_wait(4);
        event_reset_player(0);
        event_camera_take();
        event_pads_off();
        event_create_player(2, sonic_step, 6.56F, 659.17F, 40.52F, 0, 0, 0);
        stream_request_music(MUSIC_EGCARER1);
        event_set_pos(event_get_player(0), -3.11F, 659.2F, 29.84F);
        event_set_ang(event_get_player(0), 0, 0, 0);
        event_wait(1);
        event_play_action(event_get_player(2), &sonic_stand_action,
                          &sonic_texlist, 1.0F, EVENT_REPEAT, 0);
        event_look_at(event_get_player(2), 6.56F, 700.17F, 50.52F);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 0, -3.17F, 661.82F, 37.33F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0x13d7, 0x0296, 0x002f);
        if (voice_language == VOICE_JAPANESE) {
            event_talk_start(event_get_player(0), TEXT_16);
        }
        if (voice_language == VOICE_ENGLISH) {
            event_talk_start(event_get_player(0), TEXT_17);
        }
        event_voice_play(1539);
        /* @hack spelling: the first message read as
         * (*(text_language + ev0112_messages))[0]. SHC 5.1 then keeps the
         * message table's address in R13 and event_wait's in R11, as US's build
         * does (0x0cb8015a, 0x0cb80060). read as
         * ev0112_messages[text_language][0], the two trade registers, and 20 of
         * 838 words differ */
        event_message_show((*(text_language + ev0112_messages))[0]);
        event_wait(60);
        event_look_at(event_get_player(0), 6.56F, 659.17F, 40.52F);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 90, 2.18F, 661.09F, 59.3F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 90, 0x0ed7, 0x0296, 0x002f);
        event_look_at_task(event_get_player(2), event_get_player(0), 0.0F, 3.0F,
                           0.0F);
        event_wait(60);
        event_talk_start(event_get_player(2), TEXT_10);
        event_wait(60);
        event_look_at(event_get_player(2), 6.56F, 700.17F, 50.52F);
        event_talk_start(event_get_player(2), TEXT_11);
        event_voice_play(1540);
        event_message_wait(60, ev0112_messages[text_language][1]);
        event_voice_wait();
        event_talk_stop(event_get_player(2));
        event_talk_start(event_get_player(0), TEXT_12);
        event_voice_play(1541);
        event_message_wait(60, ev0112_messages[text_language][2]);
        event_talk_stop(event_get_player(0));
        event_camera_set_pos(EVENT_EASE_SMOOTH, 0, -287.82F, 527.06F, -2888.0F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0xff4c, 0x88ec, 0x0d00);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 180, 318.11F, 937.39F,
                             -887.25F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 180, 0xff4c, 0x88ec, 0x0d00);
        event_voice_play(1542);
        /* @hack redundant: a copy of the message wait below that never runs.
         * SHC writes no code for it, but counts its uses when it allocates
         * registers: 700.17F then takes FR12 rather than 50.52F, as US's build
         * has it (0x0cb800e2). without it, 24 of 838 words differ */
        if (0) {
            event_message_wait(60, ev0112_messages[text_language][3]);
        }
        event_message_wait(60, ev0112_messages[text_language][3]);
        event_voice_play(1543);
        event_message_wait(40, ev0112_messages[text_language][4]);
        event_message_wait(30, ev0112_messages[text_language][5]);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 0, 318.11F, 937.39F, -887.25F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0xff4c, 0x88ec, 0x0d00);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 240, -521.0F, 887.57F,
                             -554.83F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 240, 0xff4c, 0x88ec, 0);
        event_voice_play(1544);
        event_message_wait(60, ev0112_messages[text_language][6]);
        event_voice_play(1545);
        event_message_wait(60, ev0112_messages[text_language][7]);
        event_look_clear(event_get_player(0));
        event_camera_set_pos(EVENT_EASE_SMOOTH, 0, 2.18F, 661.09F, 59.3F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0x0ed7, 0x0296, 0x002f);
        event_play_action(event_get_player(0), &ev0112_tails_action,
                          &tails_texlist, 1.0F, EVENT_REPEAT, 0);
        event_wait(30);
        event_play_action(event_get_player(0), &tails_stand_action,
                          &tails_texlist, 1.0F, EVENT_REPEAT, 15);
        event_talk_start(event_get_player(2), TEXT_13);
        event_voice_play(1546);
        event_message_show(ev0112_messages[text_language][8]);
        event_look_clear(event_get_player(2));
        event_play_action(event_get_player(2), &ev0112_sonic_action_0,
                          &sonic_texlist, 0.5F, 0, 16);
        event_play_action(event_get_player(2), &ev0112_sonic_action_1,
                          &sonic_texlist, 1.0F, 0, 16);
        event_play_action(event_get_player(2), &sonic_jump_land_action,
                          &sonic_texlist, 1.0F, EVENT_REPEAT, 8);
        event_wait(30);
        event_look_at_task(event_get_player(0), event_get_player(2), 0.0F, 3.0F,
                           0.0F);
        event_talk_start(event_get_player(0), TEXT_14);
        event_wait(60);
        event_look_clear(event_get_player(0));
        event_talk_start(event_get_player(0), TEXT_15);
        event_camera_set_pos(EVENT_EASE_LINEAR, 70, -8.9F, 660.7F, 20.77F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 70, 0x0ed7, 0x8896, 0x002f);
        event_voice_wait();
        event_clear_motions(event_get_player(2));
        event_talk_stop(event_get_player(2));
        event_look_at(event_get_player(2), 6.56F, 700.17F, 50.52F);
        event_message_close();
        event_wait(50);
        break;
    case EVENT_END:
        event_reset_player(0);
        event_kill_player(2);
        event_camera_release();
        event_pads_on();
        break;
    case EVENT_UNLOAD:
        break;
    }
}
#endif
