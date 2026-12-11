/* EV0006, Sonic's story: Sonic finds Tails by his crashed plane. Tails shows
 * him the purple Chaos Emerald and invites him to his workshop */
#include <ninja.h>

#include "ev0006/emerald_action.h"
#include "ev0006/emerald_textures.h"
#include "ev0006/script.h"
#include "event/event.h"
#include "event/play.h"
#include "player/tails.h"
#include "player/textures.h"
#include "shared/fade.h"
#include "shared/sound.h"
#include "sound/stream.h"
#if REGION > REGION_JAPAN
#include "system/language.h"
#endif
#include "system/task.h"
#include "system/texture.h"

#define TEXT_1_LENGTH 41
#define TEXT_2_LENGTH 15
#define TEXT_3_LENGTH 25
#define TEXT_4_LENGTH 44
#define TEXT_5_LENGTH 58
#define TEXT_6_LENGTH 48
#define TEXT_7_LENGTH 41
#define TEXT_8_LENGTH 21
#define TEXT_9_LENGTH 19
#define TEXT_10_LENGTH 42
#define TEXT_11_LENGTH 38
#define TEXT_12_LENGTH 48
#define TEXT_13_LENGTH 54
#define TEXT_14_LENGTH 63
#define TEXT_15_LENGTH 6
#define TEXT_16_LENGTH 4
#define TEXT_17_LENGTH 11
#define TEXT_18_LENGTH 11
#define TEXT_19_LENGTH 7
#define TEXT_20_LENGTH 7
#define TEXT_21_LENGTH 5
#define TEXT_22_LENGTH 9
#define TEXT_23_LENGTH 2
#define TEXT_24_LENGTH 5
#if REGION > REGION_JAPAN
#define TEXT_25_LENGTH 4
#define TEXT_26_LENGTH 4
#define TEXT_27_LENGTH 3
#define TEXT_28_LENGTH 36
#define TEXT_29_LENGTH 27
#define TEXT_30_LENGTH 23
#define TEXT_31_LENGTH 53
#define TEXT_32_LENGTH 62
#define TEXT_33_LENGTH 33
#define TEXT_34_LENGTH 41
#define TEXT_35_LENGTH 56
#define TEXT_36_LENGTH 10
#define TEXT_37_LENGTH 26
#define TEXT_38_LENGTH 52
#define TEXT_39_LENGTH 32
#define TEXT_40_LENGTH 45
#define TEXT_41_LENGTH 64
#define TEXT_42_LENGTH 44
#define TEXT_43_LENGTH 41
#define TEXT_44_LENGTH 58
#define TEXT_45_LENGTH 10
#define TEXT_46_LENGTH 53
#define TEXT_47_LENGTH 45
#define TEXT_48_LENGTH 36
#define TEXT_49_LENGTH 56
#define TEXT_50_LENGTH 61
#define TEXT_51_LENGTH 47
#define TEXT_52_LENGTH 49
#define TEXT_53_LENGTH 51
#define TEXT_54_LENGTH 10
#define TEXT_55_LENGTH 40
#define TEXT_56_LENGTH 55
#define TEXT_57_LENGTH 25
#define TEXT_58_LENGTH 50
#define TEXT_59_LENGTH 64
#define TEXT_60_LENGTH 43
#define TEXT_61_LENGTH 43
#define TEXT_62_LENGTH 52
#define TEXT_63_LENGTH 9
#define TEXT_64_LENGTH 48
#define TEXT_65_LENGTH 29
#define TEXT_66_LENGTH 19
#define TEXT_67_LENGTH 52
#define TEXT_68_LENGTH 48
#define TEXT_69_LENGTH 34
#define TEXT_70_LENGTH 45
#define TEXT_71_LENGTH 64
#define TEXT_72_LENGTH 11
#define TEXT_73_LENGTH 28
#define TEXT_74_LENGTH 52
#define TEXT_75_LENGTH 23
#define TEXT_76_LENGTH 37
#define TEXT_77_LENGTH 51
#define TEXT_78_LENGTH 38
#define TEXT_79_LENGTH 34
#define TEXT_80_LENGTH 52
#define TEXT_81_LENGTH 8
#define TEXT_82_LENGTH 36
#define TEXT_83_LENGTH 35
#define TEXT_84_LENGTH 29
#define TEXT_85_LENGTH 55
#define TEXT_86_LENGTH 54
#define TEXT_87_LENGTH 29
#define TEXT_88_LENGTH 38
#define TEXT_89_LENGTH 59
#define TEXT_90_LENGTH 12
#define TEXT_91_LENGTH 24
#define TEXT_92_LENGTH 52
#define TEXT_93_LENGTH 26
#define TEXT_94_LENGTH 50
#define TEXT_95_LENGTH 58
#define TEXT_96_LENGTH 43
#define TEXT_97_LENGTH 27
#define TEXT_98_LENGTH 65
#define TEXT_99_LENGTH 11
#endif
#include "ev0006/script/text.inc"

extern NJS_ACTION sonic_walk_action;
extern NJS_ACTION sonic_stand_action;
extern NJS_ACTION tails_walk_action;

extern NJS_ACTION ev0006_sonic_action;
extern NJS_ACTION ev0006_tails_action;

#if REGION > REGION_JAPAN
/* the event's messages in each language of text_language */
static const char *ev0006_japanese_messages[18] = {
    TEXT_1, TEXT_2,  TEXT_3, TEXT_4,  TEXT_5,  NULL,    TEXT_6, TEXT_7,  TEXT_8,
    TEXT_9, TEXT_10, NULL,   TEXT_11, TEXT_12, TEXT_13, NULL,   TEXT_14, NULL};
static const char *ev0006_english_messages[18] = {
    TEXT_28, TEXT_29, TEXT_30, TEXT_31, TEXT_32, TEXT_33,
    TEXT_34, TEXT_35, TEXT_36, TEXT_37, TEXT_38, TEXT_39,
    TEXT_40, TEXT_41, TEXT_42, TEXT_43, TEXT_44, TEXT_45};
static const char *ev0006_french_messages[18] = {
    TEXT_46, TEXT_47, TEXT_48, TEXT_49, TEXT_50, TEXT_51,
    TEXT_52, TEXT_53, TEXT_54, TEXT_55, TEXT_56, TEXT_57,
    TEXT_58, TEXT_59, TEXT_60, TEXT_61, TEXT_62, TEXT_63};
static const char *ev0006_spanish_messages[18] = {
    TEXT_64, TEXT_65, TEXT_66, TEXT_67, TEXT_68, TEXT_69,
    TEXT_70, TEXT_71, TEXT_72, TEXT_73, TEXT_74, TEXT_75,
    TEXT_76, TEXT_77, TEXT_78, TEXT_79, TEXT_80, TEXT_81};
static const char *ev0006_german_messages[18] = {
    TEXT_82, TEXT_83, TEXT_84, TEXT_85, TEXT_86, TEXT_87,
    TEXT_88, TEXT_89, TEXT_90, TEXT_91, TEXT_92, TEXT_93,
    TEXT_94, TEXT_95, TEXT_96, TEXT_97, TEXT_98, TEXT_99};
/* @hack spelling: the script reads its messages as
 * (*(text_language + ev0006_messages))[k]. SHC 5.1 then keeps text_language's
 * address in R10 and the table's in R9, as the image does (0x0cb802ec,
 * 0x0cb802ee). read as ev0006_messages[text_language][k], the two trade
 * registers, and 39 of 2090 words differ. only the first read's order counts */
static const char **ev0006_messages[TEXT_LANGUAGES] = {
    ev0006_japanese_messages, ev0006_english_messages, ev0006_french_messages,
    ev0006_spanish_messages, ev0006_german_messages};

#endif
static struct task *ev0006_fade = NULL;
static struct task *ev0006_emerald = NULL;

struct texture_pvm ev0006_textures[] = {
    {"M_EM_PURPLE", &ev0006_emerald_texlist},
    {"MILES", &tails_texlist},
    {NULL, NULL},
};

#if REGION <= REGION_JAPAN
void ev0006_script(int phase)
{
    switch (phase) {
    case EVENT_LOAD:
        break;
    case EVENT_PLAY:
        event_camera_take();
        event_pads_off();
        event_take_control();
        event_reset_player(0);
        event_set_pos(event_get_player(0), -460.99F, 0.01F, 2013.55F);
        event_set_ang(event_get_player(0), 0, 0x640b, 0);
        event_clear_motions(event_get_player(0));
        event_play_action(event_get_player(0), &sonic_walk_action,
                          &sonic_texlist, 1.0F, EVENT_REPEAT, 0);
        event_create_player(3, tails_step,
                            event_get_player(0)->work->pos.x - 20.0F,
                            event_get_player(0)->work->pos.y,
                            event_get_player(0)->work->pos.z + 10.0F,
                            event_get_player(0)->work->ang.x,
                            0x4000 - event_get_player(0)->work->ang.y,
                            event_get_player(0)->work->ang.z);
        event_wait(1);
        event_clear_motions(event_get_player(3));
        event_play_action(event_get_player(3), &tails_walk_action,
                          &tails_texlist, 1.0F, EVENT_REPEAT, 0);
        event_place_actor(&ev0006_emerald, event_get_player(3)->work->pos.x,
                          event_get_player(3)->work->pos.y,
                          event_get_player(3)->work->pos.z,
                          event_get_player(3)->work->ang.x,
                          0x4000 - event_get_player(3)->work->ang.y,
                          event_get_player(3)->work->ang.z);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0xdc00, 0x6200, 0);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 0, -386.45F, 64.6F, 1920.33F);
        event_wait(1);
        stream_request_music(MUSIC_THEMILES);
        event_look_at_task(event_get_player(0), event_get_player(3), 0.0F, 6.0F,
                           0.0F);
        event_look_at_task(event_get_player(3), event_get_player(0), 0.0F, 6.0F,
                           0.0F);
        event_wait(1);
        event_run_to_speed(event_get_player(0), -450.67F, 0.01F, 1901.05F,
                           0.58F, 0.06F);
        event_run_to_speed(event_get_player(3), -460.17F, 1.01F, 1912.28F,
                           0.56F, 0.06F);
        event_wait(60);
        event_camera_set_ang(EVENT_EASE_LINEAR, 30, 0xfd00, 0x8000, 0);
        event_camera_set_pos(EVENT_EASE_LINEAR, 30, -453.86F, 8.05F, 1881.74F);
        event_wait(30);
        event_clear_motions(event_get_player(3));
        event_clear_motions(event_get_player(0));
        event_talk_stop(event_get_player(3));
        event_talk_start(event_get_player(3), TEXT_15);
        event_voice_play(950);
        event_message_show(TEXT_1);
        event_wait(1);
        event_voice_wait();
        event_talk_stop(event_get_player(3));
        event_message_close();
        event_talk_stop(event_get_player(0));
        event_talk_start(event_get_player(0), TEXT_16);
        event_voice_play(951);
        event_message_show(TEXT_2);
        event_wait(1);
        event_voice_wait();
        event_talk_stop(event_get_player(0));
        event_message_clear();
        event_wait(30);
        event_set_ang(event_get_player(3), 0, 0x6800, 0);
        event_set_ang(event_get_player(0), 0, 0xe200, 0);
        event_play_action(event_get_player(0), &sonic_stand_action,
                          &sonic_texlist, 1.0F, EVENT_REPEAT, 8);
        event_look_clear(event_get_player(0));
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0xf800, 0x1b00, 0);
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, -452.91F, 7.07F, 1927.46F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 60, 0xfb00, 0x0a00, 0);
        event_wait(40);
        event_talk_stop(event_get_player(0));
        event_talk_start(event_get_player(0), TEXT_17);
        event_voice_play(952);
        event_message_show(TEXT_3);
        event_wait(1);
        event_voice_wait();
        event_voice_play(953);
        event_message_show(TEXT_4);
        event_wait(1);
        event_voice_wait();
        event_talk_stop(event_get_player(0));
        event_message_close();
        event_wait(5);
        event_run_to_speed(
            event_get_player(3), event_get_player(0)->work->pos.x - 8.0F,
            event_get_player(0)->work->pos.y,
            event_get_player(0)->work->pos.z + 8.0F, 0.56F, 0.06F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 30, 0xfb00, 0x0400, 0);
        event_wait(30);
        event_talk_stop(event_get_player(3));
        event_talk_start(event_get_player(3), TEXT_18);
        event_voice_play(954);
        event_message_show(TEXT_5);
        event_wait(1);
        event_voice_wait();
        event_talk_stop(event_get_player(3));
        event_message_close();
        event_talk_stop(event_get_player(0));
        event_talk_start(event_get_player(0), TEXT_19);
        event_voice_play(955);
        event_message_show(TEXT_6);
        event_wait(1);
        event_voice_wait();
        event_talk_stop(event_get_player(0));
        event_message_close();
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0x0200, 0x5300, 0);
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, -442.65F, 5.6F, 1902.02F);
        event_set_pos(ev0006_emerald, event_get_player(3)->work->pos.x,
                      event_get_player(3)->work->pos.y,
                      event_get_player(3)->work->pos.z);
        event_set_ang(ev0006_emerald, event_get_player(3)->work->ang.x,
                      0x4000 - event_get_player(3)->work->ang.y,
                      event_get_player(3)->work->ang.z);
        event_talk_stop(event_get_player(3));
        event_talk_start(event_get_player(3), TEXT_20);
        event_voice_play(956);
        event_message_show(TEXT_7);
        event_wait(1);
        event_voice_wait();
        event_voice_play(957);
        event_message_show(TEXT_8);
        event_wait(1);
        event_voice_wait();
        event_talk_stop(event_get_player(3));
        event_message_close();
        event_sound_play(704, 0, 0, 0);
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0xe100, 0x6700, 0);
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, -444.47F, 26.94F, 1889.1F);
        event_play_action(event_get_player(3), &ev0006_tails_action,
                          &tails_texlist, 1.0F, EVENT_REPEAT, 0);
        event_play_action(ev0006_emerald, &ev0006_emerald_action,
                          &ev0006_emerald_texlist, 1.0F, EVENT_REPEAT, 0);
        event_wait(1);
        event_camera_set_ang(EVENT_EASE_LINEAR, 30, 0xe100, 0x6700, 0);
        event_camera_set_pos(EVENT_EASE_LINEAR, 30, -456.14F, 6.09F, 1906.57F);
        event_wait(90);
        event_message_close();
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0xfb00, 0xe100, 0);
        event_play_action(event_get_player(0), &ev0006_sonic_action,
                          &sonic_texlist, 0.3F, EVENT_REPEAT, 8);
        event_talk_stop(event_get_player(0));
        event_talk_start(event_get_player(0), TEXT_21);
        event_voice_play(958);
        event_message_show(TEXT_9);
        event_wait(1);
        event_wait(45);
        event_message_close();
        event_play_action(event_get_player(0), &sonic_stand_action,
                          &sonic_texlist, 1.0F, EVENT_REPEAT, 8);
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0xfd00, 0x5d00, 0);
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, -450.8F, 5.61F, 1901.96F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 240, 0xfd00, 0x2400, 0);
        event_camera_set_pos(EVENT_EASE_LINEAR, 240, -441.94F, 6.71F, 1917.03F);
        event_wait(1);
        event_talk_stop(event_get_player(0));
        event_wait(30);
        event_talk_stop(event_get_player(3));
        event_talk_start(event_get_player(3), TEXT_22);
        event_voice_play(959);
        event_message_show(TEXT_10);
        event_wait(1);
        event_voice_wait();
        event_wait(20);
        event_voice_play(960);
        event_message_show(TEXT_11);
        event_wait(1);
        event_voice_wait();
        event_voice_play(961);
        event_message_show(TEXT_12);
        event_wait(1);
        event_voice_wait();
        event_talk_stop(event_get_player(3));
        event_message_clear();
        event_wait(45);
        event_talk_stop(event_get_player(3));
        event_talk_start(event_get_player(3), TEXT_23);
        event_voice_play(962);
        event_message_show(TEXT_13);
        event_wait(1);
        event_voice_wait();
        event_talk_stop(event_get_player(3));
        event_look_at_task(event_get_player(0), event_get_player(3), 0.0F, 6.0F,
                           0.0F);
        event_look_clear(event_get_player(3));
        event_look_at(event_get_player(3), event_get_player(0)->work->pos.x,
                      event_get_player(0)->work->pos.y,
                      event_get_player(0)->work->pos.z);
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, -444.835F, 6.55F, 1912.076F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0x0b00, 0x1800, 0);
        event_clear_motions(event_get_player(3));
        event_clear_motions(ev0006_emerald);
        event_run_to_speed(event_get_player(3), -463.14F, 0.0F, 1878.86F, 0.46F,
                           0.05F);
        event_wait(10);
        /* Sonic turns 0x200 a step to watch Tails run off. the turn skips
         * 0xb600, so one step turns 0x400 */
        event_set_ang(event_get_player(0), 0, 0xca00, 0);
        event_wait(1);
        event_set_ang(event_get_player(0), 0, 0xc800, 0);
        event_wait(1);
        event_set_ang(event_get_player(0), 0, 0xc600, 0);
        event_wait(1);
        event_set_ang(event_get_player(0), 0, 0xc400, 0);
        event_wait(1);
        event_set_ang(event_get_player(0), 0, 0xc200, 0);
        event_wait(1);
        event_set_ang(event_get_player(0), 0, 0xc000, 0);
        event_wait(1);
        event_set_ang(event_get_player(0), 0, 0xbe00, 0);
        event_wait(1);
        event_set_ang(event_get_player(0), 0, 0xbc00, 0);
        event_wait(1);
        event_set_ang(event_get_player(0), 0, 0xba00, 0);
        event_wait(1);
        event_set_ang(event_get_player(0), 0, 0xb800, 0);
        event_wait(1);
        event_set_ang(event_get_player(0), 0, 0xb400, 0);
        event_wait(1);
        event_set_ang(event_get_player(0), 0, 0xb200, 0);
        event_wait(1);
        event_set_ang(event_get_player(0), 0, 0xb000, 0);
        event_wait(1);
        event_set_ang(event_get_player(0), 0, 0xae00, 0);
        event_wait(1);
        event_set_ang(event_get_player(0), 0, 0xac00, 0);
        event_wait(1);
        event_set_ang(event_get_player(0), 0, 0xaa00, 0);
        event_wait(1);
        event_set_ang(event_get_player(0), 0, 0xa800, 0);
        event_wait(1);
        event_set_ang(event_get_player(0), 0, 0xa600, 0);
        event_wait(1);
        event_set_ang(event_get_player(0), 0, 0xa400, 0);
        event_wait(1);
        event_set_ang(event_get_player(0), 0, 0xa200, 0);
        event_wait(1);
        event_set_ang(event_get_player(0), 0, 0xa000, 0);
        event_wait(1);
        event_set_ang(event_get_player(0), 0, 0x9e00, 0);
        event_wait(1);
        event_set_ang(event_get_player(0), 0, 0x9c00, 0);
        event_wait(1);
        event_set_ang(event_get_player(0), 0, 0x9a00, 0);
        event_wait(1);
        event_set_ang(event_get_player(0), 0, 0x9800, 0);
        event_talk_stop(event_get_player(3));
        event_talk_start(event_get_player(3), TEXT_24);
        event_voice_play(963);
        event_message_show(TEXT_14);
        event_wait(1);
        event_run_to_speed(event_get_player(3), -392.21F, 0.0F, 1844.77F, 0.46F,
                           0.05F);
        event_wait(90);
        event_message_close();
        event_talk_stop(event_get_player(3));
        ev0006_fade = event_fade_create(1.0F / 60.0F, 0.0F, 0.0F, 0.0F, 0.0F);
        event_wait(90);
        break;
    case EVENT_END:
        event_set_pos(event_get_player(0), -450.67F, 0.01F, 1901.05F);
        event_set_ang(event_get_player(0), 0, 0x9800, 0);
        event_kill_task(&ev0006_emerald);
        event_kill_player(3);
        event_reset_player(0);
        EVENT_KILL(ev0006_fade);
        event_camera_release();
        event_pads_on();
        break;
    case EVENT_UNLOAD:
        break;
    }
}
#else
void ev0006_script(int phase)
{
    switch (phase) {
    case EVENT_LOAD:
        break;
    case EVENT_PLAY:
        event_camera_take();
        event_pads_off();
        event_take_control();
        event_reset_player(0);
        event_set_pos(event_get_player(0), -460.99F, 0.01F, 2013.55F);
        event_set_ang(event_get_player(0), 0, 0x640b, 0);
        event_clear_motions(event_get_player(0));
        event_play_action(event_get_player(0), &sonic_walk_action,
                          &sonic_texlist, 1.0F, EVENT_REPEAT, 0);
        event_create_player(3, tails_step,
                            event_get_player(0)->work->pos.x - 20.0F,
                            event_get_player(0)->work->pos.y,
                            event_get_player(0)->work->pos.z + 10.0F,
                            event_get_player(0)->work->ang.x,
                            0x4000 - event_get_player(0)->work->ang.y,
                            event_get_player(0)->work->ang.z);
        event_wait(1);
        event_clear_motions(event_get_player(3));
        event_play_action(event_get_player(3), &tails_walk_action,
                          &tails_texlist, 1.0F, EVENT_REPEAT, 0);
        event_place_actor(&ev0006_emerald, event_get_player(3)->work->pos.x,
                          event_get_player(3)->work->pos.y,
                          event_get_player(3)->work->pos.z,
                          event_get_player(3)->work->ang.x,
                          0x4000 - event_get_player(3)->work->ang.y,
                          event_get_player(3)->work->ang.z);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0xdc00, 0x6200, 0);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 0, -386.45F, 64.6F, 1920.33F);
        event_wait(1);
        stream_request_music(MUSIC_THEMILES);
        event_look_at_task(event_get_player(0), event_get_player(3), 0.0F, 6.0F,
                           0.0F);
        event_look_at_task(event_get_player(3), event_get_player(0), 0.0F, 6.0F,
                           0.0F);
        event_wait(1);
        event_run_to_speed(event_get_player(0), -450.67F, 0.01F, 1901.05F,
                           0.58F, 0.06F);
        event_run_to_speed(event_get_player(3), -460.17F, 1.01F, 1912.28F,
                           0.56F, 0.06F);
        event_wait(60);
        event_camera_set_ang(EVENT_EASE_LINEAR, 30, 0xfd00, 0x8000, 0);
        event_camera_set_pos(EVENT_EASE_LINEAR, 30, -453.86F, 8.05F, 1881.74F);
        event_wait(30);
        event_clear_motions(event_get_player(3));
        event_clear_motions(event_get_player(0));
        event_talk_stop(event_get_player(3));
        event_talk_start(event_get_player(3), TEXT_15);
        event_voice_play(417);
        event_message_show((*(text_language + ev0006_messages))[0]);
        event_wait(1);
        event_voice_wait();
        event_talk_stop(event_get_player(3));
        event_message_close();
        event_talk_stop(event_get_player(0));
        event_talk_start(event_get_player(0), TEXT_16);
        event_voice_play(418);
        event_message_show((*(text_language + ev0006_messages))[1]);
        event_wait(1);
        event_voice_wait();
        event_talk_stop(event_get_player(0));
        event_message_clear();
        event_wait(30);
        event_set_ang(event_get_player(3), 0, 0x6800, 0);
        event_set_ang(event_get_player(0), 0, 0xe200, 0);
        event_play_action(event_get_player(0), &sonic_stand_action,
                          &sonic_texlist, 1.0F, EVENT_REPEAT, 8);
        event_look_clear(event_get_player(0));
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0xf800, 0x1b00, 0);
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, -452.91F, 7.07F, 1927.46F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 60, 0xfb00, 0x0a00, 0);
        event_wait(40);
        event_talk_stop(event_get_player(0));
        event_talk_start(event_get_player(0), TEXT_17);
        event_voice_play(419);
        event_message_show((*(text_language + ev0006_messages))[2]);
        event_wait(1);
        event_voice_wait();
        event_voice_play(420);
        event_message_show((*(text_language + ev0006_messages))[3]);
        event_wait(1);
        event_voice_wait();
        event_talk_stop(event_get_player(0));
        event_message_close();
        event_wait(5);
        event_run_to_speed(
            event_get_player(3), event_get_player(0)->work->pos.x - 8.0F,
            event_get_player(0)->work->pos.y,
            event_get_player(0)->work->pos.z + 8.0F, 0.56F, 0.06F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 30, 0xfb00, 0x0400, 0);
        event_wait(30);
        event_talk_stop(event_get_player(3));
        event_talk_start(event_get_player(3), TEXT_18);
        event_voice_play(421);
        event_message_wait(75, (*(text_language + ev0006_messages))[4]);
        event_message_wait(35, (*(text_language + ev0006_messages))[5]);
        event_wait(1);
        event_voice_wait();
        event_talk_stop(event_get_player(3));
        event_message_close();
        event_talk_stop(event_get_player(0));
        event_talk_start(event_get_player(0), TEXT_19);
        event_voice_play(422);
        event_message_show((*(text_language + ev0006_messages))[6]);
        event_wait(1);
        event_voice_wait();
        event_talk_stop(event_get_player(0));
        event_message_close();
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0x0200, 0x5300, 0);
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, -442.65F, 5.6F, 1902.02F);
        event_set_pos(ev0006_emerald, event_get_player(3)->work->pos.x,
                      event_get_player(3)->work->pos.y,
                      event_get_player(3)->work->pos.z);
        event_set_ang(ev0006_emerald, event_get_player(3)->work->ang.x,
                      0x4000 - event_get_player(3)->work->ang.y,
                      event_get_player(3)->work->ang.z);
        event_talk_stop(event_get_player(3));
        if (voice_language == VOICE_JAPANESE) {
            event_talk_start(event_get_player(3), TEXT_20);
        }
        if (voice_language == VOICE_ENGLISH) {
            event_talk_start(event_get_player(3), TEXT_25);
        }
        event_voice_play(423);
        event_message_show((*(text_language + ev0006_messages))[7]);
        event_wait(1);
        event_voice_wait();
        event_voice_play(424);
        event_message_show((*(text_language + ev0006_messages))[8]);
        event_wait(1);
        event_voice_wait();
        if (voice_language == VOICE_JAPANESE) {
            event_talk_stop(event_get_player(3));
        }
        if (voice_language == VOICE_ENGLISH) {
            event_talk_stop(event_get_player(3));
        }
        event_message_close();
        event_sound_play(704, 0, 0, 0);
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0xe100, 0x6700, 0);
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, -444.47F, 26.94F, 1889.1F);
        event_play_action(event_get_player(3), &ev0006_tails_action,
                          &tails_texlist, 1.0F, EVENT_REPEAT, 0);
        event_play_action(ev0006_emerald, &ev0006_emerald_action,
                          &ev0006_emerald_texlist, 1.0F, EVENT_REPEAT, 0);
        event_wait(1);
        event_camera_set_ang(EVENT_EASE_LINEAR, 30, 0xe100, 0x6700, 0);
        event_camera_set_pos(EVENT_EASE_LINEAR, 30, -456.14F, 6.09F, 1906.57F);
        event_wait(90);
        event_message_close();
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0xfb00, 0xe100, 0);
        event_play_action(event_get_player(0), &ev0006_sonic_action,
                          &sonic_texlist, 0.3F, EVENT_REPEAT, 8);
        event_talk_stop(event_get_player(0));
        event_talk_start(event_get_player(0), TEXT_21);
        event_voice_play(425);
        event_message_show((*(text_language + ev0006_messages))[9]);
        event_wait(1);
        event_wait(45);
        event_message_close();
        event_play_action(event_get_player(0), &sonic_stand_action,
                          &sonic_texlist, 1.0F, EVENT_REPEAT, 8);
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0xfd00, 0x5d00, 0);
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, -450.8F, 5.61F, 1901.96F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 240, 0xfd00, 0x2400, 0);
        event_camera_set_pos(EVENT_EASE_LINEAR, 240, -441.94F, 6.71F, 1917.03F);
        event_wait(1);
        event_talk_stop(event_get_player(0));
        event_wait(30);
        event_talk_stop(event_get_player(3));
        if (voice_language == VOICE_JAPANESE) {
            event_talk_start(event_get_player(3), TEXT_22);
        }
        if (voice_language == VOICE_ENGLISH) {
            event_talk_start(event_get_player(3), TEXT_26);
        }
        event_voice_play(426);
        event_message_wait(70, (*(text_language + ev0006_messages))[10]);
        event_message_wait(30, (*(text_language + ev0006_messages))[11]);
        event_wait(1);
        event_voice_wait();
        if (voice_language == VOICE_ENGLISH) {
            event_talk_stop(event_get_player(3));
        }
        event_wait(20);
        event_voice_play(427);
        event_message_show((*(text_language + ev0006_messages))[12]);
        if (voice_language == VOICE_ENGLISH) {
            event_talk_start(event_get_player(3), TEXT_26);
        }
        event_wait(1);
        event_voice_wait();
        if (voice_language == VOICE_ENGLISH) {
            event_talk_stop(event_get_player(3));
        }
        event_voice_play(428);
        event_message_show((*(text_language + ev0006_messages))[13]);
        if (voice_language == VOICE_ENGLISH) {
            event_talk_start(event_get_player(3), TEXT_26);
        }
        event_wait(1);
        event_voice_wait();
        if (voice_language == VOICE_JAPANESE) {
            event_talk_stop(event_get_player(3));
        }
        if (voice_language == VOICE_ENGLISH) {
            event_talk_stop(event_get_player(3));
        }
        event_message_clear();
        event_wait(45);
        event_talk_stop(event_get_player(3));
        if (voice_language == VOICE_JAPANESE) {
            event_talk_start(event_get_player(3), TEXT_23);
        }
        if (voice_language == VOICE_ENGLISH) {
            event_talk_start(event_get_player(3), TEXT_27);
        }
        event_voice_play(429);
        event_message_wait(60, (*(text_language + ev0006_messages))[14]);
        event_message_wait(60, (*(text_language + ev0006_messages))[15]);
        event_wait(1);
        event_voice_wait();
        if (voice_language == VOICE_JAPANESE) {
            event_talk_stop(event_get_player(3));
        }
        if (voice_language == VOICE_ENGLISH) {
            event_talk_stop(event_get_player(3));
        }
        event_look_at_task(event_get_player(0), event_get_player(3), 0.0F, 6.0F,
                           0.0F);
        event_look_clear(event_get_player(3));
        event_look_at(event_get_player(3), event_get_player(0)->work->pos.x,
                      event_get_player(0)->work->pos.y,
                      event_get_player(0)->work->pos.z);
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, -444.835F, 6.55F, 1912.076F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0x0b00, 0x1800, 0);
        event_clear_motions(event_get_player(3));
        event_clear_motions(ev0006_emerald);
        event_run_to_speed(event_get_player(3), -463.14F, 0.0F, 1878.86F, 0.46F,
                           0.05F);
        event_wait(10);
        /* Sonic turns 0x200 a step to watch Tails run off. the turn skips
         * 0xb600, so one step turns 0x400 */
        event_set_ang(event_get_player(0), 0, 0xca00, 0);
        event_wait(1);
        event_set_ang(event_get_player(0), 0, 0xc800, 0);
        event_wait(1);
        event_set_ang(event_get_player(0), 0, 0xc600, 0);
        event_wait(1);
        event_set_ang(event_get_player(0), 0, 0xc400, 0);
        event_wait(1);
        event_set_ang(event_get_player(0), 0, 0xc200, 0);
        event_wait(1);
        event_set_ang(event_get_player(0), 0, 0xc000, 0);
        event_wait(1);
        event_set_ang(event_get_player(0), 0, 0xbe00, 0);
        event_wait(1);
        event_set_ang(event_get_player(0), 0, 0xbc00, 0);
        event_wait(1);
        event_set_ang(event_get_player(0), 0, 0xba00, 0);
        event_wait(1);
        event_set_ang(event_get_player(0), 0, 0xb800, 0);
        event_wait(1);
        event_set_ang(event_get_player(0), 0, 0xb400, 0);
        event_wait(1);
        event_set_ang(event_get_player(0), 0, 0xb200, 0);
        event_wait(1);
        event_set_ang(event_get_player(0), 0, 0xb000, 0);
        event_wait(1);
        event_set_ang(event_get_player(0), 0, 0xae00, 0);
        event_wait(1);
        event_set_ang(event_get_player(0), 0, 0xac00, 0);
        event_wait(1);
        event_set_ang(event_get_player(0), 0, 0xaa00, 0);
        event_wait(1);
        event_set_ang(event_get_player(0), 0, 0xa800, 0);
        event_wait(1);
        event_set_ang(event_get_player(0), 0, 0xa600, 0);
        event_wait(1);
        event_set_ang(event_get_player(0), 0, 0xa400, 0);
        event_wait(1);
        event_set_ang(event_get_player(0), 0, 0xa200, 0);
        event_wait(1);
        event_set_ang(event_get_player(0), 0, 0xa000, 0);
        event_wait(1);
        event_set_ang(event_get_player(0), 0, 0x9e00, 0);
        event_wait(1);
        event_set_ang(event_get_player(0), 0, 0x9c00, 0);
        event_wait(1);
        event_set_ang(event_get_player(0), 0, 0x9a00, 0);
        event_wait(1);
        event_set_ang(event_get_player(0), 0, 0x9800, 0);
        event_talk_stop(event_get_player(3));
        event_talk_start(event_get_player(3), TEXT_24);
        event_voice_play(430);
        event_message_wait(70, (*(text_language + ev0006_messages))[16]);
        event_message_wait(40, (*(text_language + ev0006_messages))[17]);
        event_run_to_speed(event_get_player(3), -392.21F, 0.0F, 1844.77F, 0.46F,
                           0.05F);
        event_wait(120);
        event_message_close();
        event_talk_stop(event_get_player(3));
        ev0006_fade = event_fade_create(1.0F / 60.0F, 0.0F, 0.0F, 0.0F, 0.0F);
        event_wait(70);
        break;
    case EVENT_END:
        event_set_pos(event_get_player(0), -450.67F, 0.01F, 1901.05F);
        event_set_ang(event_get_player(0), 0, 0x9800, 0);
        event_kill_task(&ev0006_emerald);
        event_kill_player(3);
        event_reset_player(0);
        EVENT_KILL(ev0006_fade);
        event_camera_release();
        event_pads_on();
        break;
    case EVENT_UNLOAD:
        break;
    }
}
#endif
