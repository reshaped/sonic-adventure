/* EV0032, Tails' story: Sonic finds Tails by his crashed plane. Tails shows him
 * the purple Chaos Emerald and invites him to his workshop */
#include <ninja.h>

#include "ev0032/emerald_action.h"
#include "ev0032/emerald_textures.h"
#include "ev0032/script.h"
#include "event/event.h"
#include "event/play.h"
#include "player/sonic.h"
#include "player/textures.h"
#include "shared/sound.h"
#include "sound/stream.h"
#if REGION > REGION_JAPAN
#include "system/language.h"
#endif
#include "system/task.h"
#include "system/texture.h"

#define TEXT_1_LENGTH 30
#define TEXT_2_LENGTH 25
#define TEXT_3_LENGTH 47
#define TEXT_4_LENGTH 60
#define TEXT_5_LENGTH 48
#define TEXT_6_LENGTH 45
#define TEXT_7_LENGTH 21
#define TEXT_8_LENGTH 19
#define TEXT_9_LENGTH 42
#define TEXT_10_LENGTH 38
#define TEXT_11_LENGTH 50
#define TEXT_12_LENGTH 56
#define TEXT_13_LENGTH 63
#define TEXT_14_LENGTH 2
#define TEXT_15_LENGTH 6
#define TEXT_16_LENGTH 5
#define TEXT_17_LENGTH 3
#define TEXT_18_LENGTH 5
#define TEXT_19_LENGTH 3
#define TEXT_20_LENGTH 5
#define TEXT_21_LENGTH 7
#define TEXT_22_LENGTH 3
#define TEXT_23_LENGTH 5
#define TEXT_24_LENGTH 4
#define TEXT_25_LENGTH 4
#if REGION > REGION_JAPAN
#define TEXT_26_LENGTH 4
#define TEXT_27_LENGTH 8
#define TEXT_28_LENGTH 3
#define TEXT_29_LENGTH 40
#define TEXT_30_LENGTH 29
#define TEXT_31_LENGTH 39
#define TEXT_32_LENGTH 63
#define TEXT_33_LENGTH 35
#define TEXT_34_LENGTH 58
#define TEXT_35_LENGTH 15
#define TEXT_36_LENGTH 61
#define TEXT_37_LENGTH 29
#define TEXT_38_LENGTH 33
#define TEXT_39_LENGTH 50
#define TEXT_40_LENGTH 35
#define TEXT_41_LENGTH 51
#define TEXT_42_LENGTH 46
#define TEXT_43_LENGTH 46
#define TEXT_44_LENGTH 25
#define TEXT_45_LENGTH 41
#define TEXT_46_LENGTH 46
#define TEXT_47_LENGTH 27
#define TEXT_48_LENGTH 47
#define TEXT_49_LENGTH 39
#define TEXT_50_LENGTH 38
#define TEXT_51_LENGTH 55
#define TEXT_52_LENGTH 14
#define TEXT_53_LENGTH 66
#define TEXT_54_LENGTH 45
#define TEXT_55_LENGTH 33
#define TEXT_56_LENGTH 54
#define TEXT_57_LENGTH 34
#define TEXT_58_LENGTH 59
#define TEXT_59_LENGTH 40
#define TEXT_60_LENGTH 43
#define TEXT_61_LENGTH 22
#define TEXT_62_LENGTH 56
#define TEXT_63_LENGTH 54
#define TEXT_64_LENGTH 23
#define TEXT_65_LENGTH 39
#define TEXT_66_LENGTH 51
#define TEXT_67_LENGTH 29
#define TEXT_68_LENGTH 55
#define TEXT_69_LENGTH 16
#define TEXT_70_LENGTH 57
#define TEXT_71_LENGTH 30
#define TEXT_72_LENGTH 33
#define TEXT_73_LENGTH 54
#define TEXT_74_LENGTH 35
#define TEXT_75_LENGTH 45
#define TEXT_76_LENGTH 33
#define TEXT_77_LENGTH 42
#define TEXT_78_LENGTH 21
#define TEXT_79_LENGTH 44
#define TEXT_80_LENGTH 48
#define TEXT_81_LENGTH 36
#define TEXT_82_LENGTH 45
#define TEXT_83_LENGTH 51
#define TEXT_84_LENGTH 36
#define TEXT_85_LENGTH 70
#define TEXT_86_LENGTH 14
#define TEXT_87_LENGTH 61
#define TEXT_88_LENGTH 37
#define TEXT_89_LENGTH 42
#define TEXT_90_LENGTH 55
#define TEXT_91_LENGTH 41
#define TEXT_92_LENGTH 47
#define TEXT_93_LENGTH 56
#define TEXT_94_LENGTH 46
#define TEXT_95_LENGTH 23
#define TEXT_96_LENGTH 51
#endif
#include "ev0032/script/text.inc"

extern NJS_ACTION sonic_walk_action;
extern NJS_ACTION sonic_stand_action;
extern NJS_ACTION tails_walk_action;

extern NJS_ACTION ev0032_sonic_action;
extern NJS_ACTION ev0032_tails_action;

#if REGION > REGION_JAPAN
/* the event's messages in each language of text_language */
static const char *ev0032_japanese_messages[17] = {
    TEXT_1, TEXT_2, TEXT_3,  TEXT_4,  NULL,    TEXT_5, TEXT_6,  NULL, TEXT_7,
    TEXT_8, TEXT_9, TEXT_10, TEXT_11, TEXT_12, NULL,   TEXT_13, NULL};
static const char *ev0032_english_messages[17] = {
    TEXT_29, TEXT_30, TEXT_31, TEXT_32, TEXT_33, TEXT_34,
    TEXT_35, TEXT_36, TEXT_37, TEXT_38, TEXT_39, TEXT_40,
    TEXT_41, TEXT_42, TEXT_43, TEXT_44, TEXT_45};
static const char *ev0032_french_messages[17] = {
    TEXT_46, TEXT_47, TEXT_48, TEXT_49, TEXT_50, TEXT_51,
    TEXT_52, TEXT_53, TEXT_54, TEXT_55, TEXT_56, TEXT_57,
    TEXT_58, TEXT_59, TEXT_60, TEXT_61, TEXT_62};
static const char *ev0032_spanish_messages[17] = {
    TEXT_63, TEXT_64, TEXT_65, TEXT_66, TEXT_67, TEXT_68,
    TEXT_69, TEXT_70, TEXT_71, TEXT_72, TEXT_73, TEXT_74,
    TEXT_75, TEXT_76, TEXT_77, TEXT_78, TEXT_79};
static const char *ev0032_german_messages[17] = {
    TEXT_80, TEXT_81, TEXT_82, TEXT_83, TEXT_84, TEXT_85,
    TEXT_86, TEXT_87, TEXT_88, TEXT_89, TEXT_90, TEXT_91,
    TEXT_92, TEXT_93, TEXT_94, TEXT_95, TEXT_96};
/* @hack spelling: the script reads its messages as
 * (*(text_language + ev0032_messages))[k]. SHC 5.1 then keeps text_language's
 * address in R11 and the table's in R12, as the image does (0x0cb8033e,
 * 0x0cb80340). read as ev0032_messages[text_language][k], the two trade
 * registers, and 37 of 1834 words differ. only the first read's order counts */
static const char **ev0032_messages[TEXT_LANGUAGES] = {
    ev0032_japanese_messages, ev0032_english_messages, ev0032_french_messages,
    ev0032_spanish_messages, ev0032_german_messages};

#endif
static struct task *ev0032_emerald = NULL;

#if REGION <= REGION_JAPAN
void ev0032_script(int phase)
{
    switch (phase) {
    case EVENT_LOAD:
        break;
    case EVENT_PLAY:
        event_camera_take();
        event_pads_off();
        event_take_control();
        event_reset_player(0);
        stream_request_music(MUSIC_THESONIC);
        event_set_pos(event_get_player(0), -470.99F, 0.01F, 2023.55F);
        event_set_ang(event_get_player(0), 0, 0x640b, 0);
        event_play_action(event_get_player(0), &tails_walk_action,
                          &tails_texlist, 1.0F, EVENT_REPEAT, 0);
        event_place_actor(&ev0032_emerald, event_get_player(0)->work->pos.x,
                          event_get_player(0)->work->pos.y,
                          event_get_player(0)->work->pos.z,
                          event_get_player(0)->work->ang.x,
                          0x4000 - event_get_player(0)->work->ang.y,
                          event_get_player(0)->work->ang.z);
        event_create_player(2, sonic_step,
                            event_get_player(0)->work->pos.x + 20.0F,
                            event_get_player(0)->work->pos.y,
                            event_get_player(0)->work->pos.z - 10.0F,
                            event_get_player(0)->work->ang.x,
                            0x4000 - event_get_player(0)->work->ang.y,
                            event_get_player(0)->work->ang.z);
        event_wait(1);
        event_play_action(event_get_player(2), &sonic_walk_action,
                          &sonic_texlist, 1.0F, EVENT_REPEAT, 0);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0xd200, 0x8500, 0);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 0, -439.7F, 100.41F, 1916.57F);
        event_wait(1);
        event_look_at_task(event_get_player(2), event_get_player(0), 0.0F, 6.0F,
                           0.0F);
        event_look_at_task(event_get_player(0), event_get_player(2), 0.0F, 6.0F,
                           0.0F);
        event_wait(1);
        event_run_to_speed(event_get_player(2), -450.67F, 0.01F, 1901.05F,
                           0.58F, 3.0F);
        event_run_to_speed(event_get_player(0), -460.17F, 1.01F, 1912.28F,
                           0.56F, 3.0F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 90, 0xd200, 0x8500, 0);
        event_camera_set_pos(EVENT_EASE_LINEAR, 90, -447.7F, 66.97F, 1931.85F);
        event_wait(90);
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0xfd00, 0xb800, 0);
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, -495.04F, 12.73F, 1963.44F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 110, 0xfd00, 0xd400, 0);
        event_camera_set_pos(EVENT_EASE_LINEAR, 110, -467.969F, 5.2386F,
                             1920.849F);
        event_wait(60);
        event_run_clear(event_get_player(0));
        event_run_clear(event_get_player(2));
        event_wait(1);
        event_run_to_speed(event_get_player(2), -450.67F, 0.01F, 1901.05F,
                           0.58F, 3.0F);
        event_run_to_speed(event_get_player(0), -457.17F, 1.01F, 1917.28F,
                           0.56F, 3.0F);
        event_clear_motions(event_get_player(2));
        event_clear_motions(event_get_player(0));
        event_talk_start(event_get_player(2), TEXT_14);
        event_voice_play(1184);
        event_message_show(TEXT_1);
        event_wait(1);
        event_voice_wait();
        event_talk_stop(event_get_player(2));
        event_message_clear();
        event_wait(30);
        event_set_ang(event_get_player(0), 0, 0x7200, 0);
        event_set_ang(event_get_player(2), 0, 0xea00, 0);
        event_look_clear(event_get_player(2));
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0xfd00, 0xb400, 0);
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, -485.13F, 7.67F, 1917.63F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 200, 0xfd00, 0xc700, 0);
        event_wait(60);
        event_camera_set_pos(EVENT_EASE_LINEAR, 140, -475.3F, 6.93F, 1915.92F);
        event_talk_start(event_get_player(2), TEXT_15);
        event_voice_play(1185);
        event_message_show(TEXT_2);
        event_wait(1);
        event_voice_wait();
        event_voice_play(1186);
        event_message_show(TEXT_3);
        event_wait(1);
        event_voice_wait();
        event_talk_stop(event_get_player(2));
        event_play_action(event_get_player(2), &sonic_stand_action,
                          &sonic_texlist, 1.0F, EVENT_REPEAT, 16);
        event_message_close();
        event_run_to_speed(event_get_player(0), -457.17F, 1.01F, 1913.28F,
                           0.56F, 0.06F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 90, 0xfd00, 0x9100, 0);
        event_camera_set_pos(EVENT_EASE_LINEAR, 90, -465.538F, 7.67F, 1888.11F);
        event_run_wait(event_get_player(0));
        event_set_ang(event_get_player(0), 0, 0x7200, 0);
        event_wait(40);
        event_talk_start(event_get_player(0), TEXT_16);
        event_voice_play(1187);
        event_message_show(TEXT_4);
        event_wait(1);
        event_voice_wait();
        event_talk_stop(event_get_player(0));
        event_message_close();
        event_wait(10);
        event_talk_stop(event_get_player(2));
        event_talk_start(event_get_player(2), TEXT_17);
        event_voice_play(1188);
        event_message_show(TEXT_5);
        event_wait(1);
        event_voice_wait();
        event_talk_stop(event_get_player(2));
        event_message_close();
        event_wait(1);
        event_camera_look_at_task(EVENT_EASE_SMOOTH, 120, event_get_player(0),
                                  0.0F, 6.0F, 0.0F, 0);
        event_camera_set_pos(EVENT_EASE_LINEAR, 120, -458.137F, 8.437F,
                             1883.174F);
        event_set_pos(ev0032_emerald, event_get_player(0)->work->pos.x,
                      event_get_player(0)->work->pos.y,
                      event_get_player(0)->work->pos.z);
        event_set_ang(ev0032_emerald, event_get_player(0)->work->ang.x,
                      0x4000 - event_get_player(0)->work->ang.y,
                      event_get_player(0)->work->ang.z);
        event_talk_start(event_get_player(0), TEXT_18);
        event_voice_play(1189);
        event_message_show(TEXT_6);
        event_wait(1);
        event_voice_wait();
        event_talk_stop(event_get_player(0));
        event_wait(1);
        event_talk_start(event_get_player(0), TEXT_19);
        event_voice_play(1190);
        event_message_show(TEXT_7);
        event_wait(1);
        event_voice_wait();
        event_talk_stop(event_get_player(0));
        event_message_close();
        event_camera_look_clear();
        event_wait(1);
        event_sound_play(704, 0, 0, 0);
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0xe300, 0x7500, 0);
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, -451.03F, 21.11F, 1891.95F);
        event_play_action(event_get_player(0), &ev0032_tails_action,
                          &tails_texlist, 1.0F, EVENT_REPEAT, 0);
        event_play_action(ev0032_emerald, &ev0032_emerald_action,
                          &ev0032_emerald_texlist, 1.0F, EVENT_REPEAT, 0);
        event_wait(1);
        event_camera_set_ang(EVENT_EASE_LINEAR, 20, 0xe300, 0x7500, 0);
        event_camera_set_pos(EVENT_EASE_LINEAR, 20, -455.47F, 6.74F, 1908.0F);
        event_wait(50);
        event_play_action(event_get_player(2), &ev0032_sonic_action,
                          &sonic_texlist, 0.3F, EVENT_REPEAT, 8);
        event_talk_stop(event_get_player(2));
        event_talk_start(event_get_player(2), TEXT_20);
        event_voice_play(1191);
        event_message_show(TEXT_8);
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0xfd00, 0xe200, 0);
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, -458.277F, 5.85F, 1910.37F);
        event_wait(5);
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0xfd00, 0xe200, 0);
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, -457.61F, 5.78F, 1909.64F);
        event_wait(5);
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0xfd00, 0xe200, 0);
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, -458.277F, 5.85F, 1910.37F);
        event_wait(5);
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0xfd00, 0xe200, 0);
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, -457.61F, 5.78F, 1909.64F);
        event_wait(5);
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0xfd00, 0xe200, 0);
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, -458.277F, 5.85F, 1910.37F);
        event_wait(5);
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0xfd00, 0xe200, 0);
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, -457.61F, 5.78F, 1909.64F);
        event_wait(5);
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0xfd00, 0xe200, 0);
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, -458.277F, 5.85F, 1910.37F);
        event_wait(5);
        event_camera_set_ang(EVENT_EASE_LINEAR, 30, 0xfe00, 0xe300, 0);
        event_camera_set_pos(EVENT_EASE_LINEAR, 30, -462.28F, 6.27F, 1914.82F);
        event_wait(1);
        event_wait(1);
        event_voice_wait();
        event_talk_stop(event_get_player(2));
        event_message_close();
        event_camera_orbit(EVENT_EASE_LINEAR, 240, event_get_player(0), 7.0F, 0,
                           0x8000, 0, 0, 0, 0, 10.0F, 10.0F);
        event_camera_look_at_task(EVENT_EASE_SMOOTH, 0, event_get_player(0),
                                  0.0F, 6.0F, 0.0F, 0);
        event_clear_motions(event_get_player(2));
        event_set_pos(event_get_player(2), -445.67F, 0.01F, 1901.05F);
        event_talk_start(event_get_player(0), TEXT_21);
        event_voice_play(1192);
        event_message_show(TEXT_9);
        event_wait(1);
        event_voice_wait();
        event_talk_stop(event_get_player(0));
        event_wait(20);
        event_talk_start(event_get_player(0), TEXT_22);
        event_voice_play(1193);
        event_message_show(TEXT_10);
        event_wait(1);
        event_voice_wait();
        event_talk_stop(event_get_player(0));
        event_wait(1);
        event_talk_start(event_get_player(0), TEXT_23);
        event_voice_play(1194);
        event_message_show(TEXT_11);
        event_wait(1);
        event_voice_wait();
        event_talk_stop(event_get_player(0));
        event_message_clear();
        event_wait(60);
        event_talk_start(event_get_player(0), TEXT_24);
        event_voice_play(1195);
        event_message_show(TEXT_12);
        event_wait(1);
        event_voice_wait();
        event_talk_stop(event_get_player(0));
        event_camera_look_clear();
        event_look_clear(event_get_player(0));
        event_look_at_task(event_get_player(0), event_get_player(2), 0.0F, 6.0F,
                           0.0F);
        event_camera_orbit(EVENT_EASE_LINEAR, 150, event_get_player(0), 7.0F, 0,
                           0x4000, 0, 0, -0x1000, 0, 10.0F, 40.0F);
        event_camera_look_at_task(EVENT_EASE_SMOOTH, 0, event_get_player(0),
                                  0.0F, 6.0F, 0.0F, 0);
        event_run_to_speed(event_get_player(0), -450.29F, 0.01F, 1865.426F,
                           0.46F, 3.0F);
        event_clear_motions(event_get_player(0));
        event_clear_motions(ev0032_emerald);
        event_talk_start(event_get_player(0), TEXT_25);
        event_voice_play(1196);
        event_message_show(TEXT_13);
        event_wait(10);
        event_wait(30);
        event_look_clear(event_get_player(0));
        event_run_to_speed(event_get_player(0), -416.5F, 0.01F, 1848.117F,
                           0.46F, 3.0F);
        event_wait(1);
        event_voice_wait();
        event_talk_stop(event_get_player(0));
        event_message_close();
        event_kill_player(2);
        event_wait(40);
        event_camera_look_clear();
        event_wait(1);
        break;
    case EVENT_END:
        event_set_pos(event_get_player(0), -416.5F, 0.01F, 1848.117F);
        event_set_ang(event_get_player(0), 0, 0x646d, 0);
        event_reset_player(0);
        event_kill_player(2);
        event_kill_task(&ev0032_emerald);
        event_camera_release();
        event_pads_on();
        break;
    case EVENT_UNLOAD:
        break;
    }
}
#else
void ev0032_script(int phase)
{
    switch (phase) {
    case EVENT_LOAD:
        break;
    case EVENT_PLAY:
        event_camera_take();
        event_pads_off();
        event_take_control();
        event_reset_player(0);
        stream_request_music(MUSIC_THESONIC);
        event_set_pos(event_get_player(0), -470.99F, 0.01F, 2023.55F);
        event_set_ang(event_get_player(0), 0, 0x640b, 0);
        event_play_action(event_get_player(0), &tails_walk_action,
                          &tails_texlist, 1.0F, EVENT_REPEAT, 0);
        event_place_actor(&ev0032_emerald, event_get_player(0)->work->pos.x,
                          event_get_player(0)->work->pos.y,
                          event_get_player(0)->work->pos.z,
                          event_get_player(0)->work->ang.x,
                          0x4000 - event_get_player(0)->work->ang.y,
                          event_get_player(0)->work->ang.z);
        event_create_player(2, sonic_step,
                            event_get_player(0)->work->pos.x + 20.0F,
                            event_get_player(0)->work->pos.y,
                            event_get_player(0)->work->pos.z - 10.0F,
                            event_get_player(0)->work->ang.x,
                            0x4000 - event_get_player(0)->work->ang.y,
                            event_get_player(0)->work->ang.z);
        event_wait(1);
        event_play_action(event_get_player(2), &sonic_walk_action,
                          &sonic_texlist, 1.0F, EVENT_REPEAT, 0);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0xd200, 0x8500, 0);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 0, -439.7F, 100.41F, 1916.57F);
        event_wait(1);
        event_look_at_task(event_get_player(2), event_get_player(0), 0.0F, 6.0F,
                           0.0F);
        event_look_at_task(event_get_player(0), event_get_player(2), 0.0F, 6.0F,
                           0.0F);
        event_wait(1);
        event_run_to_speed(event_get_player(2), -450.67F, 0.01F, 1901.05F,
                           0.58F, 3.0F);
        event_run_to_speed(event_get_player(0), -460.17F, 1.01F, 1912.28F,
                           0.56F, 3.0F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 90, 0xd200, 0x8500, 0);
        event_camera_set_pos(EVENT_EASE_LINEAR, 90, -447.7F, 66.97F, 1931.85F);
        event_wait(90);
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0xfd00, 0xb800, 0);
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, -495.04F, 12.73F, 1963.44F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 110, 0xfd00, 0xd400, 0);
        event_camera_set_pos(EVENT_EASE_LINEAR, 110, -467.969F, 5.2386F,
                             1920.849F);
        event_wait(60);
        event_run_clear(event_get_player(0));
        event_run_clear(event_get_player(2));
        event_wait(1);
        event_run_to_speed(event_get_player(2), -450.67F, 0.01F, 1901.05F,
                           0.58F, 3.0F);
        event_run_to_speed(event_get_player(0), -457.17F, 1.01F, 1917.28F,
                           0.56F, 3.0F);
        event_clear_motions(event_get_player(2));
        event_clear_motions(event_get_player(0));
        event_talk_start(event_get_player(2), TEXT_14);
        event_voice_play(625);
        event_message_show((*(text_language + ev0032_messages))[0]);
        event_wait(1);
        event_voice_wait();
        event_talk_stop(event_get_player(2));
        event_message_clear();
        event_wait(30);
        event_set_ang(event_get_player(0), 0, 0x7200, 0);
        event_set_ang(event_get_player(2), 0, 0xea00, 0);
        event_look_clear(event_get_player(2));
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0xfd00, 0xb400, 0);
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, -485.13F, 7.67F, 1917.63F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 200, 0xfd00, 0xc700, 0);
        event_wait(60);
        event_camera_set_pos(EVENT_EASE_LINEAR, 140, -475.3F, 6.93F, 1915.92F);
        event_talk_start(event_get_player(2), TEXT_15);
        event_voice_play(626);
        event_message_show((*(text_language + ev0032_messages))[1]);
        event_wait(1);
        event_voice_wait();
        event_voice_play(627);
        event_message_show((*(text_language + ev0032_messages))[2]);
        event_wait(1);
        event_voice_wait();
        event_talk_stop(event_get_player(2));
        event_play_action(event_get_player(2), &sonic_stand_action,
                          &sonic_texlist, 1.0F, EVENT_REPEAT, 16);
        event_message_close();
        event_run_to_speed(event_get_player(0), -457.17F, 1.01F, 1913.28F,
                           0.56F, 0.06F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 90, 0xfd00, 0x9100, 0);
        event_camera_set_pos(EVENT_EASE_LINEAR, 90, -465.538F, 7.67F, 1888.11F);
        event_run_wait(event_get_player(0));
        event_set_ang(event_get_player(0), 0, 0x7200, 0);
        event_wait(40);
        event_talk_start(event_get_player(0), TEXT_16);
        event_voice_play(628);
        event_message_show((*(text_language + ev0032_messages))[3]);
        event_wait(75);
        event_message_show((*(text_language + ev0032_messages))[4]);
        event_wait(1);
        event_voice_wait();
        event_talk_stop(event_get_player(0));
        event_message_close();
        event_wait(10);
        event_talk_stop(event_get_player(2));
        if (voice_language == VOICE_JAPANESE) {
            event_talk_start(event_get_player(2), TEXT_17);
        }
        if (voice_language == VOICE_ENGLISH) {
            event_talk_start(event_get_player(2), TEXT_26);
        }
        event_voice_play(629);
        event_message_show((*(text_language + ev0032_messages))[5]);
        event_wait(1);
        event_voice_wait();
        if (voice_language == VOICE_JAPANESE) {
            event_talk_stop(event_get_player(2));
        }
        if (voice_language == VOICE_ENGLISH) {
            event_talk_stop(event_get_player(2));
        }
        event_message_close();
        event_wait(1);
        event_camera_look_at_task(EVENT_EASE_SMOOTH, 120, event_get_player(0),
                                  0.0F, 6.0F, 0.0F, 0);
        event_camera_set_pos(EVENT_EASE_LINEAR, 120, -458.137F, 8.437F,
                             1883.174F);
        event_set_pos(ev0032_emerald, event_get_player(0)->work->pos.x,
                      event_get_player(0)->work->pos.y,
                      event_get_player(0)->work->pos.z);
        event_set_ang(ev0032_emerald, event_get_player(0)->work->ang.x,
                      0x4000 - event_get_player(0)->work->ang.y,
                      event_get_player(0)->work->ang.z);
        if (voice_language == VOICE_JAPANESE) {
            event_talk_start(event_get_player(0), TEXT_18);
        }
        if (voice_language == VOICE_ENGLISH) {
            event_talk_start(event_get_player(0), TEXT_27);
        }
        event_voice_play(630);
        event_message_show((*(text_language + ev0032_messages))[6]);
        event_wait(20);
        event_message_show((*(text_language + ev0032_messages))[7]);
        event_wait(1);
        event_voice_wait();
        if (voice_language == VOICE_JAPANESE) {
            event_talk_stop(event_get_player(0));
        }
        if (voice_language == VOICE_ENGLISH) {
            event_talk_stop(event_get_player(0));
        }
        event_wait(1);
        event_talk_start(event_get_player(0), TEXT_19);
        event_voice_play(631);
        event_message_show((*(text_language + ev0032_messages))[8]);
        event_wait(1);
        event_voice_wait();
        event_talk_stop(event_get_player(0));
        event_message_close();
        event_camera_look_clear();
        event_wait(1);
        event_sound_play(704, 0, 0, 0);
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0xe300, 0x7500, 0);
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, -451.03F, 21.11F, 1891.95F);
        event_play_action(event_get_player(0), &ev0032_tails_action,
                          &tails_texlist, 1.0F, EVENT_REPEAT, 0);
        event_play_action(ev0032_emerald, &ev0032_emerald_action,
                          &ev0032_emerald_texlist, 1.0F, EVENT_REPEAT, 0);
        event_wait(1);
        event_camera_set_ang(EVENT_EASE_LINEAR, 20, 0xe300, 0x7500, 0);
        event_camera_set_pos(EVENT_EASE_LINEAR, 20, -455.47F, 6.74F, 1908.0F);
        event_wait(50);
        event_play_action(event_get_player(2), &ev0032_sonic_action,
                          &sonic_texlist, 0.3F, EVENT_REPEAT, 8);
        event_talk_stop(event_get_player(2));
        if (voice_language == VOICE_JAPANESE) {
            event_talk_start(event_get_player(2), TEXT_20);
        }
        if (voice_language == VOICE_ENGLISH) {
            event_talk_start(event_get_player(2), TEXT_28);
        }
        event_voice_play(632);
        event_message_show((*(text_language + ev0032_messages))[9]);
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0xec00, 0xe300, 0);
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, -453.28F, 8.27F, 1904.82F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 25, 0x0100, 0xe700, 0);
        event_camera_set_pos(EVENT_EASE_LINEAR, 25, -457.6F, 5.12F, 1911.6F);
        event_wait(25);
        event_camera_set_ang(EVENT_EASE_LINEAR, 50, 0xfe00, 0xe300, 0);
        event_camera_set_pos(EVENT_EASE_LINEAR, 50, -462.28F, 6.27F, 1914.82F);
        event_voice_wait();
        event_talk_stop(event_get_player(2));
        event_message_close();
        event_camera_orbit(EVENT_EASE_LINEAR, 240, event_get_player(0), 7.0F, 0,
                           0x8000, 0, 0, 0, 0, 10.0F, 10.0F);
        event_camera_look_at_task(EVENT_EASE_SMOOTH, 0, event_get_player(0),
                                  0.0F, 6.0F, 0.0F, 0);
        event_clear_motions(event_get_player(2));
        event_set_pos(event_get_player(2), -445.67F, 0.01F, 1901.05F);
        event_talk_start(event_get_player(0), TEXT_21);
        event_voice_play(633);
        event_message_show((*(text_language + ev0032_messages))[10]);
        event_wait(1);
        event_voice_wait();
        event_talk_stop(event_get_player(0));
        event_wait(20);
        event_talk_start(event_get_player(0), TEXT_22);
        event_voice_play(634);
        event_message_show((*(text_language + ev0032_messages))[11]);
        event_wait(1);
        event_voice_wait();
        event_talk_stop(event_get_player(0));
        event_wait(1);
        event_talk_start(event_get_player(0), TEXT_23);
        event_voice_play(635);
        event_message_show((*(text_language + ev0032_messages))[12]);
        event_wait(1);
        event_voice_wait();
        event_talk_stop(event_get_player(0));
        event_message_clear();
        event_wait(60);
        event_talk_start(event_get_player(0), TEXT_24);
        event_voice_play(636);
        event_message_show((*(text_language + ev0032_messages))[13]);
        event_wait(40);
        event_message_show((*(text_language + ev0032_messages))[14]);
        event_wait(1);
        event_voice_wait();
        event_talk_stop(event_get_player(0));
        event_camera_look_clear();
        event_look_clear(event_get_player(0));
        event_look_at_task(event_get_player(0), event_get_player(2), 0.0F, 6.0F,
                           0.0F);
        event_camera_orbit(EVENT_EASE_LINEAR, 150, event_get_player(0), 7.0F, 0,
                           0x4000, 0, 0, -0x1000, 0, 10.0F, 40.0F);
        event_camera_look_at_task(EVENT_EASE_SMOOTH, 0, event_get_player(0),
                                  0.0F, 6.0F, 0.0F, 0);
        event_run_to_speed(event_get_player(0), -450.29F, 0.01F, 1865.426F,
                           0.46F, 3.0F);
        event_clear_motions(event_get_player(0));
        event_clear_motions(ev0032_emerald);
        event_talk_start(event_get_player(0), TEXT_25);
        event_voice_play(637);
        event_message_show((*(text_language + ev0032_messages))[15]);
        event_wait(25);
        event_message_show((*(text_language + ev0032_messages))[16]);
        event_wait(10);
        event_wait(30);
        event_look_clear(event_get_player(0));
        event_run_to_speed(event_get_player(0), -416.5F, 0.01F, 1848.117F,
                           0.46F, 3.0F);
        event_wait(1);
        event_voice_wait();
        event_talk_stop(event_get_player(0));
        event_message_close();
        event_kill_player(2);
        event_wait(40);
        event_camera_look_clear();
        event_wait(1);
        break;
    case EVENT_END:
        event_set_pos(event_get_player(0), -416.5F, 0.01F, 1848.117F);
        event_set_ang(event_get_player(0), 0, 0x646d, 0);
        event_reset_player(0);
        event_kill_player(2);
        event_kill_task(&ev0032_emerald);
        event_camera_release();
        event_pads_on();
        break;
    case EVENT_UNLOAD:
        break;
    }
}
#endif

struct texture_pvm ev0032_textures[] = {
    {"SONIC", &sonic_texlist},
    {"M_EM_PURPLE", &ev0032_emerald_texlist},
    {NULL, NULL},
};
