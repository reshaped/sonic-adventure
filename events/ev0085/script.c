/* EV0085, Knuckles' story: in the past, Tikal pleads with her father
 * Pachacamac, who wants the seven Chaos Emeralds */
#include <ninja.h>

#include "ev0085/pachacamac_textures.h"
#include "ev0085/script.h"
#include "event/event.h"
#include "event/play.h"
#include "shared/fade.h"
#include "shared/sound.h"
#include "sound/sound.h"
#include "sound/stream.h"
#if REGION > REGION_JAPAN
#include "system/language.h"
#endif
#include "system/task.h"
#include "system/texture.h"
#include "tikal_prog/tikal.h"

#define TEXT_1_LENGTH 17
#define TEXT_2_LENGTH 47
#define TEXT_3_LENGTH 27
#define TEXT_4_LENGTH 30
#define TEXT_5_LENGTH 54
#define TEXT_6_LENGTH 27
#define TEXT_7_LENGTH 54
#define TEXT_8_LENGTH 9
#define TEXT_9_LENGTH 2
#define TEXT_10_LENGTH 2
#define TEXT_11_LENGTH 5
#define TEXT_12_LENGTH 3
#define TEXT_13_LENGTH 4
#define TEXT_14_LENGTH 2
#if REGION > REGION_JAPAN
#define TEXT_15_LENGTH 2
#define TEXT_16_LENGTH 24
#define TEXT_17_LENGTH 54
#define TEXT_18_LENGTH 39
#define TEXT_19_LENGTH 31
#define TEXT_20_LENGTH 51
#define TEXT_21_LENGTH 35
#define TEXT_22_LENGTH 50
#define TEXT_23_LENGTH 18
#define TEXT_24_LENGTH 21
#define TEXT_25_LENGTH 48
#define TEXT_26_LENGTH 37
#define TEXT_27_LENGTH 34
#define TEXT_28_LENGTH 39
#define TEXT_29_LENGTH 39
#define TEXT_30_LENGTH 53
#define TEXT_31_LENGTH 23
#define TEXT_32_LENGTH 33
#define TEXT_33_LENGTH 66
#define TEXT_34_LENGTH 35
#define TEXT_35_LENGTH 36
#define TEXT_36_LENGTH 46
#define TEXT_37_LENGTH 37
#define TEXT_38_LENGTH 60
#define TEXT_39_LENGTH 21
#define TEXT_40_LENGTH 22
#define TEXT_41_LENGTH 54
#define TEXT_42_LENGTH 32
#define TEXT_43_LENGTH 35
#define TEXT_44_LENGTH 55
#define TEXT_45_LENGTH 33
#define TEXT_46_LENGTH 62
#define TEXT_47_LENGTH 23
#endif
#include "ev0085/script/text.inc"

extern NJS_ACTION ev0085_pachacamac_action_0;
extern NJS_ACTION ev0085_pachacamac_action_1;
extern NJS_ACTION ev0085_tikal_action_0;
extern NJS_ACTION ev0085_tikal_action_1;
extern NJS_ACTION ev0085_tikal_action_2;

#if REGION > REGION_JAPAN
/* the event's messages in each language of text_language */
static const char *ev0085_japanese_messages[8] = {
    TEXT_1, TEXT_2, TEXT_3, TEXT_4, TEXT_5, TEXT_6, TEXT_7, TEXT_8};
static const char *ev0085_english_messages[8] = {
    TEXT_16, TEXT_17, TEXT_18, TEXT_19, TEXT_20, TEXT_21, TEXT_22, TEXT_23};
static const char *ev0085_french_messages[8] = {
    TEXT_24, TEXT_25, TEXT_26, TEXT_27, TEXT_28, TEXT_29, TEXT_30, TEXT_31};
static const char *ev0085_spanish_messages[8] = {
    TEXT_32, TEXT_33, TEXT_34, TEXT_35, TEXT_36, TEXT_37, TEXT_38, TEXT_39};
static const char *ev0085_german_messages[8] = {
    TEXT_40, TEXT_41, TEXT_42, TEXT_43, TEXT_44, TEXT_45, TEXT_46, TEXT_47};
static const char **ev0085_messages[TEXT_LANGUAGES] = {
    ev0085_japanese_messages, ev0085_english_messages, ev0085_french_messages,
    ev0085_spanish_messages, ev0085_german_messages};

#endif
static struct task *ev0085_pachacamac = NULL;
/* the white fade that ends the event */
static struct task *ev0085_fade = NULL;

#if REGION <= REGION_JAPAN
void ev0085_script(int phase)
{
    switch (phase) {
    case EVENT_LOAD:
        break;
    case EVENT_PLAY:
        event_sound_init(1);
        event_reset_player(0);
        event_camera_take();
        event_pads_off();
        event_take_control();
        stream_request_music(MUSIC_TICAL);
        event_set_pos(event_get_player(0), 0.0F, 0.0F, 973.08F);
        event_set_ang(event_get_player(0), 0, 0, 0);
        event_create_player(2, tikal_player_step, 5.138F, 0.0F, 1212.25F, 0,
                            0xe800, 0);
        event_wait(1);
        event_place_actor(
            &ev0085_pachacamac, event_get_player(2)->work->pos.x - 10.0F,
            event_get_player(2)->work->pos.y + 7.0F,
            event_get_player(2)->work->pos.z + 10.0F, 0, 0x3800, 0);
        event_play_action(ev0085_pachacamac, &ev0085_pachacamac_action_1,
                          &ev0085_pachacamac_texlist, 1.0F, EVENT_REPEAT, 4);
        event_set_flags(ev0085_pachacamac, EVENT_IGNORE_GROUND);
        event_set_shadow(ev0085_pachacamac, 1.0F);
        event_play_action(event_get_player(2), &ev0085_tikal_action_1,
                          &tikal_texlist, 1.0F, EVENT_REPEAT, 4);
        event_wait(1);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 0, 0.0F, 8.654F, 1237.928F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0, 0, 0);
        event_camera_set_fov(EVENT_EASE_SMOOTH, 1, 0x038e);
        event_wait(1);
        event_camera_set_fov(EVENT_EASE_LINEAR, 120, 0x31c7);
        event_wait(120);
        event_talk_start(event_get_player(2), TEXT_9);
        event_voice_play(1553);
        event_message_show(TEXT_1);
        event_wait(1);
        event_voice_wait();
        event_talk_stop(event_get_player(2));
        event_message_close();
        event_camera_set_pos(EVENT_EASE_SMOOTH, 0, 7.331F, 4.3F, 1228.047F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0x0d00, 0x3c00, 0);
        event_camera_set_ang(EVENT_EASE_LINEAR, 160, 0x0d00, 0x3000, 0);
        event_voice_play(1554);
        event_message_show(TEXT_2);
        event_wait(1);
        event_voice_wait();
        event_message_close();
        event_wait(30);
        event_voice_play(1555);
        event_message_show(TEXT_3);
        event_wait(5);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 0, 0.27F, 7.654F, 1218.332F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0, 0xe500, 0);
        event_wait(1);
        event_voice_wait();
        event_camera_set_pos(EVENT_EASE_LINEAR, 10, 1.5F, 7.654F, 1216.755F);
        event_voice_play(1556);
        event_talk_start(event_get_player(2), TEXT_10);
        event_message_show(TEXT_4);
        event_wait(1);
        event_voice_wait();
        event_talk_stop(event_get_player(2));
        event_message_close();
        event_clear_motions(event_get_player(2));
        event_play_action(event_get_player(2), &ev0085_tikal_action_0,
                          &tikal_texlist, 0.4F, 0, 0);
        event_play_action(event_get_player(2), &ev0085_tikal_action_2,
                          &tikal_texlist, 1.0F, EVENT_REPEAT, 0);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 0, -1.793F, 4.848F, 1238.687F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0x0600, 0x0300, 0);
        event_set_ang(event_get_player(2), 0, 0xe800, 0);
        event_camera_set_pos(EVENT_EASE_LINEAR, 200, -18.92F, 6.277F,
                             1206.072F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 200, 0x0400, 0xa700, 0);
        event_voice_play(1557);
        event_talk_start(event_get_player(2), TEXT_11);
        event_message_show(TEXT_5);
        event_wait(1);
        event_voice_wait();
        event_talk_stop(event_get_player(2));
        event_wait(30);
        event_voice_play(1558);
        event_talk_start(event_get_player(2), TEXT_12);
        event_message_show(TEXT_6);
        event_wait(1);
        event_voice_wait();
        event_message_close();
        event_talk_stop(event_get_player(2));
        event_camera_look_clear();
        event_camera_set_pos(EVENT_EASE_SMOOTH, 0, 3.63F, 6.134F, 1234.204F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0x0400, 0x1b00, 0);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 100, 7.331F, 12.1F, 1230.95F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 100, 0xf600, 0x2900, 0);
        event_voice_play(1559);
        event_talk_start(event_get_player(2), TEXT_13);
        event_message_show(TEXT_7);
        event_wait(1);
        event_play_action(ev0085_pachacamac, &ev0085_pachacamac_action_0,
                          &ev0085_pachacamac_texlist, 0.5F, 0, 4);
        event_play_action(ev0085_pachacamac, &ev0085_pachacamac_action_1,
                          &ev0085_pachacamac_texlist, 1.0F, EVENT_REPEAT, 4);
        event_voice_wait();
        event_talk_stop(event_get_player(2));
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, 1.5F, 7.654F, 1216.755F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0, 0xe500, 0);
        event_talk_start(event_get_player(2), TEXT_14);
        event_voice_play(1560);
        event_message_show(TEXT_8);
        event_wait(1);
        event_voice_wait();
        event_talk_stop(event_get_player(2));
        event_message_close();
        event_camera_set_pos(EVENT_EASE_SMOOTH, 0, 0.296F, 2.093F, 1015.216F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0x0600, 0, 0);
        event_camera_set_fov(EVENT_EASE_SMOOTH, 1, 0x4e39);
        event_wait(1);
        event_camera_set_pos(EVENT_EASE_LINEAR, 100, 0.296F, 7.375F, 979.605F);
        event_camera_set_fov(EVENT_EASE_LINEAR, 100, 0x31c7);
        event_wait(30);
        event_sound_start(0, SE_TIKAL_CHIME, 88);
        ev0085_fade = event_fade_create(1.0F / 60.0F, 0.0F, 1.0F, 1.0F, 1.0F);
        event_wait(90);
        break;
    case EVENT_END:
        event_camera_release();
        event_pads_on();
        event_sound_stop_all();
        EVENT_KILL(ev0085_fade);
        event_reset_player(0);
        event_kill_player(2);
        event_kill_task(&ev0085_pachacamac);
        break;
    case EVENT_UNLOAD:
        break;
    }
}
#else
void ev0085_script(int phase)
{
    switch (phase) {
    case EVENT_LOAD:
        break;
    case EVENT_PLAY:
        event_sound_init(1);
        event_reset_player(0);
        event_camera_take();
        event_pads_off();
        event_take_control();
        stream_request_music(MUSIC_TICAL);
        event_set_pos(event_get_player(0), 0.0F, 0.0F, 973.08F);
        event_set_ang(event_get_player(0), 0, 0, 0);
        event_create_player(2, tikal_player_step, 5.138F, 0.0F, 1212.25F, 0,
                            0xe800, 0);
        event_wait(1);
        event_place_actor(
            &ev0085_pachacamac, event_get_player(2)->work->pos.x - 10.0F,
            event_get_player(2)->work->pos.y + 7.0F,
            event_get_player(2)->work->pos.z + 10.0F, 0, 0x3800, 0);
        event_play_action(ev0085_pachacamac, &ev0085_pachacamac_action_1,
                          &ev0085_pachacamac_texlist, 1.0F, EVENT_REPEAT, 4);
        event_set_flags(ev0085_pachacamac, EVENT_IGNORE_GROUND);
        event_set_shadow(ev0085_pachacamac, 1.0F);
        event_play_action(event_get_player(2), &ev0085_tikal_action_1,
                          &tikal_texlist, 1.0F, EVENT_REPEAT, 4);
        event_wait(1);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 0, 0.0F, 8.654F, 1237.928F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0, 0, 0);
        event_camera_set_fov(EVENT_EASE_SMOOTH, 1, 0x038e);
        event_wait(1);
        event_camera_set_fov(EVENT_EASE_LINEAR, 120, 0x31c7);
        event_wait(120);
        event_talk_start(event_get_player(2), TEXT_9);
        event_voice_play(1024);
        /* @hack spelling: the first message's table indexed as *(text_language
         * + table), index first, which has SHC 5.1 load text_language's address
         * into R9 (MOV.L at 0x0cb801aa), as the image does; as
         * table[text_language], 33 of 1042 words differ */
        event_message_show((*(text_language + ev0085_messages))[0]);
        event_wait(1);
        event_voice_wait();
        event_talk_stop(event_get_player(2));
        event_message_close();
        event_camera_set_pos(EVENT_EASE_SMOOTH, 0, 7.331F, 4.3F, 1228.047F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0x0d00, 0x3c00, 0);
        event_camera_set_ang(EVENT_EASE_LINEAR, 160, 0x0d00, 0x3000, 0);
        event_voice_play(1025);
        event_message_show(ev0085_messages[text_language][1]);
        event_wait(1);
        event_voice_wait();
        event_message_close();
        event_wait(30);
        event_voice_play(1026);
        event_message_show(ev0085_messages[text_language][2]);
        event_wait(5);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 0, 0.27F, 6.9F, 1218.332F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0, 0xe500, 0);
        event_wait(1);
        event_voice_wait();
        event_camera_set_pos(EVENT_EASE_LINEAR, 8, 1.5F, 6.7F, 1216.755F);
        event_voice_play(1027);
        event_talk_start(event_get_player(2), TEXT_10);
        event_message_show(ev0085_messages[text_language][3]);
        event_wait(1);
        event_voice_wait();
        event_talk_stop(event_get_player(2));
        event_message_close();
        event_clear_motions(event_get_player(2));
        event_play_action(event_get_player(2), &ev0085_tikal_action_0,
                          &tikal_texlist, 0.4F, 0, 0);
        event_play_action(event_get_player(2), &ev0085_tikal_action_2,
                          &tikal_texlist, 1.0F, EVENT_REPEAT, 0);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 0, -1.793F, 4.848F, 1238.687F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0x0600, 0x0300, 0);
        event_set_ang(event_get_player(2), 0, 0xe800, 0);
        event_camera_set_pos(EVENT_EASE_LINEAR, 200, -18.92F, 6.277F,
                             1206.072F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 200, 0x0400, 0xa700, 0);
        event_voice_play(1028);
        event_talk_start(event_get_player(2), TEXT_11);
        event_message_show(ev0085_messages[text_language][4]);
        event_wait(1);
        event_voice_wait();
        event_talk_stop(event_get_player(2));
        event_wait(30);
        event_voice_play(1029);
        if (voice_language == VOICE_JAPANESE) {
            event_talk_start(event_get_player(2), TEXT_12);
        }
        if (voice_language == VOICE_ENGLISH) {
            event_talk_start(event_get_player(2), TEXT_9);
        }
        event_message_show(ev0085_messages[text_language][5]);
        event_wait(1);
        event_voice_wait();
        event_message_close();
        if (voice_language == VOICE_JAPANESE) {
            event_talk_stop(event_get_player(2));
        }
        if (voice_language == VOICE_ENGLISH) {
            event_talk_stop(event_get_player(2));
        }
        event_camera_look_clear();
        event_camera_set_pos(EVENT_EASE_SMOOTH, 0, -8.2F, 7.6F, 1233.9F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0x0091, 0xf970, 0);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 110, -4.14F, 7.62F, 1232.95F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 110, 0x0091, 0xfd70, 0);
        event_voice_play(1030);
        event_talk_start(event_get_player(2), TEXT_13);
        event_message_show(ev0085_messages[text_language][6]);
        event_wait(1);
        event_play_action(ev0085_pachacamac, &ev0085_pachacamac_action_0,
                          &ev0085_pachacamac_texlist, 0.5F, 0, 4);
        event_play_action(ev0085_pachacamac, &ev0085_pachacamac_action_1,
                          &ev0085_pachacamac_texlist, 1.0F, EVENT_REPEAT, 4);
        event_voice_wait();
        event_talk_stop(event_get_player(2));
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, 1.5F, 7.85F, 1216.755F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0xf800, 0xe500, 0);
        event_talk_start(event_get_player(2), TEXT_14);
        event_talk_start(event_get_player(2), TEXT_15);
        event_voice_play(1031);
        event_message_show(ev0085_messages[text_language][7]);
        event_wait(1);
        event_voice_wait();
        if (voice_language == VOICE_JAPANESE) {
            event_talk_stop(event_get_player(2));
        }
        if (voice_language == VOICE_ENGLISH) {
            event_talk_stop(event_get_player(2));
        }
        event_message_close();
        event_camera_set_pos(EVENT_EASE_SMOOTH, 0, 0.296F, 2.093F, 1015.216F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0x0600, 0, 0);
        event_camera_set_fov(EVENT_EASE_SMOOTH, 1, 0x4e39);
        event_wait(1);
        event_camera_set_pos(EVENT_EASE_LINEAR, 100, 0.296F, 7.375F, 979.605F);
        event_camera_set_fov(EVENT_EASE_LINEAR, 100, 0x31c7);
        event_wait(30);
        event_sound_start(0, SE_TIKAL_CHIME, 88);
        ev0085_fade = event_fade_create(1.0F / 60.0F, 0.0F, 1.0F, 1.0F, 1.0F);
        event_wait(90);
        break;
    case EVENT_END:
        event_camera_release();
        event_pads_on();
        event_sound_stop_all();
        EVENT_KILL(ev0085_fade);
        event_reset_player(0);
        event_kill_player(2);
        event_kill_task(&ev0085_pachacamac);
        break;
    case EVENT_UNLOAD:
        break;
    }
}
#endif

struct texture_pvm ev0085_textures[] = {
    {"EV_K_PATYA", &ev0085_pachacamac_texlist},
    {"TIKAL", &tikal_texlist},
    {NULL, NULL},
};
