/* EV0082, Knuckles' story: in Station Square, Knuckles resolves to gather the
 * Master Emerald's scattered pieces. he looks around and decides he can only
 * search at random */
#include <ninja.h>

#include "ev0082/script.h"
#include "event/event.h"
#include "event/play.h"
#include "player/textures.h"
#include "sound/stream.h"
#if REGION > REGION_JAPAN
#include "system/language.h"
#endif
#include "system/task.h"
#include "system/texture.h"

#define TEXT_1_LENGTH 71
#define TEXT_2_LENGTH 63
#define TEXT_3_LENGTH 31
#define TEXT_4_LENGTH 7
#define TEXT_5_LENGTH 17
#define TEXT_6_LENGTH 2
#if REGION > REGION_JAPAN
#define TEXT_7_LENGTH 4
#define TEXT_8_LENGTH 4
#define TEXT_9_LENGTH 42
#define TEXT_10_LENGTH 23
#define TEXT_11_LENGTH 18
#define TEXT_12_LENGTH 28
#define TEXT_13_LENGTH 48
#define TEXT_14_LENGTH 43
#define TEXT_15_LENGTH 22
#define TEXT_16_LENGTH 23
#define TEXT_17_LENGTH 46
#define TEXT_18_LENGTH 32
#define TEXT_19_LENGTH 43
#define TEXT_20_LENGTH 22
#define TEXT_21_LENGTH 52
#define TEXT_22_LENGTH 57
#define TEXT_23_LENGTH 63
#define TEXT_24_LENGTH 11
#define TEXT_25_LENGTH 28
#define TEXT_26_LENGTH 39
#define TEXT_27_LENGTH 41
#endif
#include "ev0082/script/text.inc"

extern NJS_ACTION knuckles_stand_action;

/* @hack type: ev0082_knuckles_action_0 declared as an array, which script.c
 * passes by its name. SHC then keeps the first look's z, 1551.04, in FR14 and
 * its y, 4.31, in FR15 (0x0cb80280, 0x0cb80284). as one NJS_ACTION passed as
 * &ev0082_knuckles_action_0, SHC holds them in FR12 and FR14 and the x, 53.03,
 * in FR15, and 94 of 670 words differ */
extern NJS_ACTION ev0082_knuckles_action_0[];
extern NJS_ACTION ev0082_knuckles_action_1;

#if REGION > REGION_JAPAN
/* the event's messages in each language of text_language */
static const char *ev0082_japanese_messages[5] = {TEXT_1, NULL, TEXT_2, NULL,
                                                  TEXT_3};
static const char *ev0082_english_messages[5] = {TEXT_9, TEXT_10, TEXT_11,
                                                 TEXT_12, TEXT_13};
static const char *ev0082_french_messages[5] = {TEXT_14, TEXT_15, TEXT_16,
                                                TEXT_17, TEXT_18};
static const char *ev0082_spanish_messages[5] = {TEXT_19, TEXT_15, TEXT_20,
                                                 TEXT_21, TEXT_22};
static const char *ev0082_german_messages[5] = {TEXT_23, TEXT_24, TEXT_25,
                                                TEXT_26, TEXT_27};
static const char **ev0082_messages[TEXT_LANGUAGES] = {
    ev0082_japanese_messages, ev0082_english_messages, ev0082_french_messages,
    ev0082_spanish_messages, ev0082_german_messages};

#endif
void ev0082_script(int phase)
{
    switch (phase) {
    case EVENT_LOAD:
        break;
    case EVENT_PLAY:
        event_reset_player(0);
        event_camera_take();
        event_pads_off();
        event_take_control();
        stream_request_music(MUSIC_S_SQUARE);
        event_set_pos(event_get_player(0), 63.29F, 0.05F, 1495.52F);
        event_set_ang(event_get_player(0), 0, 0, 0);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0x0900, 0x9300, 0);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 0, 58.54F, 4.61F, 1488.2F);
        event_camera_set_pos(EVENT_EASE_LINEAR, 100, 53.27F, 1.98F, 1477.8F);
        event_wait(60);
        event_camera_set_pos(EVENT_EASE_LINEAR, 0,
                             event_get_player(0)->work->pos.x + 10.0F,
                             event_get_player(0)->work->pos.y + 8.0F,
                             event_get_player(0)->work->pos.z + 23.0F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0xfb00, 0x1100, 0);
        event_camera_set_pos(EVENT_EASE_LINEAR, 480,
                             event_get_player(0)->work->pos.x + 5.46F,
                             event_get_player(0)->work->pos.y + 6.6F,
                             event_get_player(0)->work->pos.z + 12.8F);
        event_clear_motions(event_get_player(0));
        event_play_action(event_get_player(0), ev0082_knuckles_action_0,
                          &knuckles_texlist, 0.5F, 0, 8);
        event_play_action(event_get_player(0), &ev0082_knuckles_action_1,
                          &knuckles_texlist, 1.0F, EVENT_REPEAT, 0);
        event_wait(60);
        event_talk_stop(event_get_player(0));
#if REGION <= REGION_JAPAN
        event_talk_start(event_get_player(0), TEXT_4);
        event_voice_play(1546);
        event_message_show(TEXT_1);
        event_wait(100);
        event_talk_stop(event_get_player(0));
        event_message_clear();
#else
        if (voice_language == VOICE_JAPANESE) {
            event_talk_start(event_get_player(0), TEXT_4);
        }
        if (voice_language == VOICE_ENGLISH) {
            event_talk_start(event_get_player(0), TEXT_4);
        }
        event_voice_play(1017);
        /* @hack spelling: the first message's table indexed as *(text_language
         * + table), index first, which has SHC 5.1 load text_language's address
         * into R8 (MOV.L at 0x0cb80224), as the image does; as
         * table[text_language], 47 of 1002 words differ */
        event_message_show((*(text_language + ev0082_messages))[0]);
        event_wait(40);
        event_message_show(ev0082_messages[text_language][1]);
        event_wait(20);
        if (voice_language == VOICE_ENGLISH) {
            event_talk_stop(event_get_player(0));
        }
        event_wait(15);
        if (voice_language == VOICE_JAPANESE) {
            event_talk_stop(event_get_player(0));
        }
        event_message_close();
#endif
        event_play_action(event_get_player(0), &knuckles_stand_action,
                          &knuckles_texlist, 1.0F, EVENT_REPEAT, 8);
        event_wait(10);
        event_look_clear(event_get_player(0));
        event_wait(2);
        /* from here to TEXT_2, Knuckles looks from side to side, at a new
         * point every step or two */
        event_look_at(event_get_player(0), 53.03F, 4.31F, 1551.04F);
        event_wait(1);
        event_look_at(event_get_player(0), 44.92F, 4.31F, 1549.01F);
        event_wait(2);
        event_look_at(event_get_player(0), 32.34F, 7.26F, 1543.06F);
        event_wait(2);
        event_look_at(event_get_player(0), 44.92F, 6.52F, 1549.01F);
        event_wait(1);
        event_look_at(event_get_player(0), 53.03F, 5.78F, 1551.04F);
        event_wait(1);
        event_look_at(event_get_player(0), 64.34F, 5.04F, 1551.86F);
        event_wait(2);
        event_look_at(event_get_player(0), 75.2F, 4.31F, 1550.5F);
        event_wait(1);
        event_look_at(event_get_player(0), 83.21F, 4.31F, 1548.07F);
        event_wait(1);
        event_look_at(event_get_player(0), 93.16F, 4.31F, 1543.06F);
        event_wait(2);
        event_look_at(event_get_player(0), 83.21F, 4.31F, 1548.07F);
        event_wait(1);
        event_look_at(event_get_player(0), 75.2F, 4.31F, 1550.5F);
        event_wait(1);
        event_look_at(event_get_player(0), 64.34F, 4.31F, 1551.86F);
        event_wait(1);
        event_look_at(event_get_player(0), 53.03F, 4.31F, 1551.04F);
        event_wait(1);
        event_look_at(event_get_player(0), 44.92F, 4.31F, 1549.01F);
        event_wait(2);
        event_look_at(event_get_player(0), 32.34F, 4.31F, 1543.06F);
        event_wait(2);
        event_look_at(event_get_player(0), 44.92F, 4.31F, 1549.01F);
        event_wait(1);
        event_look_at(event_get_player(0), 53.03F, 4.31F, 1551.04F);
        event_wait(1);
        event_look_at(event_get_player(0), 64.34F, 4.31F, 1551.86F);
        event_wait(1);
        event_look_at(event_get_player(0), 75.2F, 4.31F, 1550.5F);
        event_wait(1);
        event_look_at(event_get_player(0), 83.21F, 4.31F, 1548.07F);
        event_wait(1);
        event_look_at(event_get_player(0), 93.16F, 4.31F, 1543.06F);
        event_wait(1);
        event_look_at(event_get_player(0), 83.21F, 4.31F, 1548.07F);
        event_wait(1);
        event_look_at(event_get_player(0), 75.2F, 4.31F, 1550.5F);
        event_wait(1);
        event_look_at(event_get_player(0), 64.34F, 4.31F, 1551.86F);
        event_wait(1);
        event_look_at(event_get_player(0), 53.03F, 4.31F, 1551.04F);
        event_wait(1);
        event_look_at(event_get_player(0), 44.92F, 4.31F, 1549.01F);
        event_wait(2);
        event_look_at(event_get_player(0), 32.34F, 4.31F, 1543.06F);
        event_wait(2);
        event_look_at(event_get_player(0), 44.92F, 4.31F, 1549.01F);
        event_wait(1);
        event_look_at(event_get_player(0), 53.03F, 4.31F, 1551.04F);
        event_wait(1);
        event_look_at(event_get_player(0), 64.34F, 4.31F, 1551.86F);
        event_wait(1);
        event_talk_stop(event_get_player(0));
#if REGION <= REGION_JAPAN
        event_talk_start(event_get_player(0), TEXT_5);
        event_voice_play(1547);
        event_message_wait(100, TEXT_2);
        event_voice_wait();
        event_talk_stop(event_get_player(0));
        event_wait(20);
        event_talk_stop(event_get_player(0));
        event_talk_start(event_get_player(0), TEXT_6);
        event_voice_play(1548);
        event_message_wait(60, TEXT_3);
#else
        if (voice_language == VOICE_JAPANESE) {
            event_talk_start(event_get_player(0), TEXT_5);
        }
        if (voice_language == VOICE_ENGLISH) {
            event_talk_start(event_get_player(0), TEXT_7);
        }
        event_voice_play(1018);
        event_message_show(ev0082_messages[text_language][2]);
        event_wait(30);
        event_message_show(ev0082_messages[text_language][3]);
        event_wait(50);
        event_voice_wait();
        if (voice_language == VOICE_JAPANESE) {
            event_talk_stop(event_get_player(0));
        }
        if (voice_language == VOICE_ENGLISH) {
            event_talk_stop(event_get_player(0));
        }
        event_wait(20);
        event_talk_stop(event_get_player(0));
        if (voice_language == VOICE_JAPANESE) {
            event_talk_start(event_get_player(0), TEXT_6);
        }
        if (voice_language == VOICE_ENGLISH) {
            event_talk_start(event_get_player(0), TEXT_8);
        }
        event_voice_play(1019);
        event_message_wait(60, ev0082_messages[text_language][4]);
#endif
        event_talk_stop(event_get_player(0));
        event_wait(60);
        break;
    case EVENT_END:
        event_set_pos(event_get_player(0), 63.29F, 0.05F, 1495.52F);
        event_set_ang(event_get_player(0), 0, 0, 0);
        event_reset_player(0);
        event_camera_release();
        event_pads_on();
        break;
    case EVENT_UNLOAD:
        break;
    }
}

struct texture_pvm ev0082_textures[] = {{NULL, NULL}};
