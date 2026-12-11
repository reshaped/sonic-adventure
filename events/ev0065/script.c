/* EV0065, Amy's story: E-102 comes to Amy's cell for her bird. she begs him for
 * help, and he lets them go */
#include <ninja.h>

#include "adv0130/jdoor.h"
#include "ev0065/amy_action_6.h"
#include "ev0065/script.h"
#include "event/event.h"
#include "event/play.h"
#include "player/e102.h"
#include "player/textures.h"
#include "progress/progress.h"
#if REGION > REGION_JAPAN
#include "shared/bird.h"
#endif
#include "shared/move.h"
#include "shared/sound.h"
#include "sound/sound.h"
#include "sound/stream.h"
#if REGION > REGION_JAPAN
#include "system/language.h"
#endif
#include "system/task.h"
#include "system/texture.h"
#include "vmu/vibration.h"

#define TEXT_1_LENGTH 13
#define TEXT_2_LENGTH 17
#define TEXT_3_LENGTH 9
#define TEXT_4_LENGTH 29
#define TEXT_5_LENGTH 18
#define TEXT_6_LENGTH 9
#define TEXT_7_LENGTH 25
#define TEXT_8_LENGTH 39
#define TEXT_9_LENGTH 17
#define TEXT_10_LENGTH 15
#define TEXT_11_LENGTH 52
#define TEXT_12_LENGTH 22
#define TEXT_13_LENGTH 54
#define TEXT_14_LENGTH 16
#define TEXT_15_LENGTH 48
#define TEXT_16_LENGTH 15
#define TEXT_17_LENGTH 9
#define TEXT_18_LENGTH 49
#define TEXT_19_LENGTH 27
#define TEXT_20_LENGTH 9
#define TEXT_21_LENGTH 5
#define TEXT_22_LENGTH 11
#define TEXT_23_LENGTH 16
#define TEXT_24_LENGTH 54
#define TEXT_25_LENGTH 11
#define TEXT_26_LENGTH 49
#define TEXT_27_LENGTH 45
#define TEXT_28_LENGTH 25
#define TEXT_29_LENGTH 3
#define TEXT_30_LENGTH 1
#define TEXT_31_LENGTH 2
#define TEXT_32_LENGTH 3
#define TEXT_33_LENGTH 7
#define TEXT_34_LENGTH 1
#define TEXT_35_LENGTH 3
#define TEXT_36_LENGTH 2
#define TEXT_37_LENGTH 1
#define TEXT_38_LENGTH 2
#define TEXT_39_LENGTH 2
#define TEXT_40_LENGTH 3
#if REGION > REGION_JAPAN
#define TEXT_41_LENGTH 22
#define TEXT_42_LENGTH 18
#define TEXT_43_LENGTH 18
#define TEXT_44_LENGTH 6
#define TEXT_45_LENGTH 28
#define TEXT_46_LENGTH 13
#define TEXT_47_LENGTH 9
#define TEXT_48_LENGTH 35
#define TEXT_49_LENGTH 34
#define TEXT_50_LENGTH 18
#define TEXT_51_LENGTH 21
#define TEXT_52_LENGTH 31
#define TEXT_53_LENGTH 21
#define TEXT_54_LENGTH 27
#define TEXT_55_LENGTH 19
#define TEXT_56_LENGTH 57
#define TEXT_57_LENGTH 11
#define TEXT_58_LENGTH 12
#define TEXT_59_LENGTH 71
#define TEXT_60_LENGTH 30
#define TEXT_61_LENGTH 12
#define TEXT_62_LENGTH 9
#define TEXT_63_LENGTH 10
#define TEXT_64_LENGTH 21
#define TEXT_65_LENGTH 49
#define TEXT_66_LENGTH 20
#define TEXT_67_LENGTH 40
#define TEXT_68_LENGTH 49
#define TEXT_69_LENGTH 39
#define TEXT_70_LENGTH 31
#define TEXT_71_LENGTH 13
#define TEXT_72_LENGTH 22
#define TEXT_73_LENGTH 5
#define TEXT_74_LENGTH 34
#define TEXT_75_LENGTH 13
#define TEXT_76_LENGTH 14
#define TEXT_77_LENGTH 24
#define TEXT_78_LENGTH 37
#define TEXT_79_LENGTH 24
#define TEXT_80_LENGTH 21
#define TEXT_81_LENGTH 41
#define TEXT_82_LENGTH 27
#define TEXT_83_LENGTH 28
#define TEXT_84_LENGTH 23
#define TEXT_85_LENGTH 63
#define TEXT_86_LENGTH 11
#define TEXT_87_LENGTH 19
#define TEXT_88_LENGTH 60
#define TEXT_89_LENGTH 26
#define TEXT_90_LENGTH 13
#define TEXT_91_LENGTH 9
#define TEXT_92_LENGTH 11
#define TEXT_93_LENGTH 27
#define TEXT_94_LENGTH 62
#define TEXT_95_LENGTH 16
#define TEXT_96_LENGTH 35
#define TEXT_97_LENGTH 48
#define TEXT_98_LENGTH 31
#define TEXT_99_LENGTH 16
#define TEXT_100_LENGTH 24
#define TEXT_101_LENGTH 16
#define TEXT_102_LENGTH 5
#define TEXT_103_LENGTH 29
#define TEXT_104_LENGTH 15
#define TEXT_105_LENGTH 13
#define TEXT_106_LENGTH 31
#define TEXT_107_LENGTH 51
#define TEXT_108_LENGTH 22
#define TEXT_109_LENGTH 23
#define TEXT_110_LENGTH 41
#define TEXT_111_LENGTH 28
#define TEXT_112_LENGTH 22
#define TEXT_113_LENGTH 21
#define TEXT_114_LENGTH 58
#define TEXT_115_LENGTH 13
#define TEXT_116_LENGTH 11
#define TEXT_117_LENGTH 73
#define TEXT_118_LENGTH 28
#define TEXT_119_LENGTH 16
#define TEXT_120_LENGTH 6
#define TEXT_121_LENGTH 15
#define TEXT_122_LENGTH 23
#define TEXT_123_LENGTH 59
#define TEXT_124_LENGTH 17
#define TEXT_125_LENGTH 39
#define TEXT_126_LENGTH 55
#define TEXT_127_LENGTH 40
#define TEXT_128_LENGTH 28
#define TEXT_129_LENGTH 20
#define TEXT_130_LENGTH 19
#define TEXT_131_LENGTH 6
#define TEXT_132_LENGTH 27
#define TEXT_133_LENGTH 13
#define TEXT_134_LENGTH 13
#define TEXT_135_LENGTH 38
#define TEXT_136_LENGTH 35
#define TEXT_137_LENGTH 19
#define TEXT_138_LENGTH 20
#define TEXT_139_LENGTH 25
#define TEXT_140_LENGTH 23
#define TEXT_141_LENGTH 33
#define TEXT_142_LENGTH 21
#define TEXT_143_LENGTH 50
#define TEXT_144_LENGTH 11
#define TEXT_145_LENGTH 18
#define TEXT_146_LENGTH 62
#define TEXT_147_LENGTH 34
#define TEXT_148_LENGTH 16
#define TEXT_149_LENGTH 9
#define TEXT_150_LENGTH 16
#define TEXT_151_LENGTH 24
#define TEXT_152_LENGTH 45
#define TEXT_153_LENGTH 24
#define TEXT_154_LENGTH 37
#define TEXT_155_LENGTH 59
#define TEXT_156_LENGTH 49
#endif
#include "ev0065/script/text.inc"

/* in the Egg Carrier, where this event plays, the flag of each gate and floor
 * switch of adv0130/jdoor.h placed with an x angle of 2. the flags below 64
 * are the act's own, cleared as it starts, so in the Mystic Ruins this one is
 * FLAG_STATION_DOOR */
#define FLAG_JDOOR_2 (JDOOR_FLAGS + 2)

extern NJS_ACTION amy_stand_action;
extern NJS_ACTION amy_run_action;
extern NJS_ACTION e102_stand_action;
extern NJS_ACTION e102_walk_action;
extern NJS_ACTION e102_slide_stop_action;
extern NJS_ACTION e102_slide_stand_action;
extern NJS_ACTION e102_pull_action;

extern NJS_ACTION ev0065_amy_action_0;
extern NJS_ACTION ev0065_amy_action_1;
extern NJS_ACTION ev0065_amy_action_2;
extern NJS_ACTION ev0065_amy_action_3;
extern NJS_ACTION ev0065_amy_action_4;
extern NJS_ACTION ev0065_amy_action_5;
extern NJS_ACTION ev0065_bird_action_7;
extern NJS_ACTION ev0065_e102_action_1;
extern NJS_ACTION ev0065_e102_action_2;
/* @hack type: ev0065_e102_action_0 declared as an array, which script.c passes
 * by its name. SHC then keeps event_run_to_speed's accel, 0.06F, in FR12 (FMOV
 * FR12,FR8 at 0x0cb8046a). as one NJS_ACTION passed as &ev0065_e102_action_0,
 * FR12 takes the speed, 0.75F, and 28 of ev0065_script's 2930 words differ */
extern NJS_ACTION ev0065_e102_action_0[];

#if REGION > REGION_JAPAN
/* the event's messages in each language of text_language */
static const char *ev0065_japanese_messages[29] = {
    NULL,    TEXT_1,  TEXT_2,  TEXT_3,  TEXT_4,  TEXT_5,  TEXT_6,  TEXT_7,
    TEXT_8,  TEXT_9,  TEXT_10, TEXT_11, TEXT_12, TEXT_13, TEXT_14, TEXT_15,
    TEXT_16, TEXT_17, TEXT_18, TEXT_19, TEXT_20, TEXT_21, TEXT_22, TEXT_23,
    TEXT_24, TEXT_25, TEXT_26, TEXT_27, TEXT_28};
static const char *ev0065_english_messages[29] = {
    TEXT_41, TEXT_42, TEXT_43, TEXT_44, TEXT_45, TEXT_46, TEXT_47, TEXT_48,
    TEXT_49, TEXT_50, TEXT_51, TEXT_52, TEXT_53, TEXT_54, TEXT_55, TEXT_56,
    TEXT_57, TEXT_58, TEXT_59, TEXT_60, TEXT_61, TEXT_62, TEXT_63, TEXT_64,
    TEXT_65, TEXT_66, TEXT_67, TEXT_68, TEXT_69};
static const char *ev0065_french_messages[29] = {
    TEXT_70, TEXT_71, TEXT_72, TEXT_73, TEXT_74, TEXT_75, TEXT_76, TEXT_77,
    TEXT_78, TEXT_79, TEXT_80, TEXT_81, TEXT_82, TEXT_83, TEXT_84, TEXT_85,
    TEXT_86, TEXT_87, TEXT_88, TEXT_89, TEXT_90, TEXT_91, TEXT_92, TEXT_93,
    TEXT_94, TEXT_95, TEXT_96, TEXT_97, TEXT_98};
static const char *ev0065_spanish_messages[29] = {
    TEXT_99,  TEXT_100, TEXT_101, TEXT_102, TEXT_103, TEXT_104,
    TEXT_105, TEXT_106, TEXT_107, TEXT_108, TEXT_109, TEXT_110,
    TEXT_111, TEXT_112, TEXT_113, TEXT_114, TEXT_115, TEXT_116,
    TEXT_117, TEXT_118, TEXT_119, TEXT_120, TEXT_121, TEXT_122,
    TEXT_123, TEXT_124, TEXT_125, TEXT_126, TEXT_127};
static const char *ev0065_german_messages[29] = {
    TEXT_128, TEXT_129, TEXT_130, TEXT_131, TEXT_132, TEXT_133,
    TEXT_134, TEXT_135, TEXT_136, TEXT_137, TEXT_138, TEXT_139,
    TEXT_140, TEXT_141, TEXT_142, TEXT_143, TEXT_144, TEXT_145,
    TEXT_146, TEXT_147, TEXT_148, TEXT_149, TEXT_150, TEXT_151,
    TEXT_152, TEXT_153, TEXT_154, TEXT_155, TEXT_156};
static const char **ev0065_messages[TEXT_LANGUAGES] = {
    ev0065_japanese_messages, ev0065_english_messages, ev0065_french_messages,
    ev0065_spanish_messages, ev0065_german_messages};

#endif
static struct task *ev0065_bird = NULL;

#if REGION <= REGION_JAPAN
void ev0065_script(int phase)
{
    switch (phase) {
    case EVENT_LOAD:
        break;
    case EVENT_PLAY:
        event_camera_take();
        event_pads_off();
        event_take_control();
        event_wait(1);
        event_reset_player(0);
        sound_load_file("e_00bf.mlt");
        event_camera_set_pos(EVENT_EASE_SMOOTH, 0, 100.2F, 24.2F, 72.55F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0xff00, 0xff00, 0);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 120, -100.0F, 24.2F, 72.55F);
        event_set_pos(event_get_player(0), -100.0F, 0.0F, -33.37F);
        event_set_ang(event_get_player(0), 0, 0xf215, 0);
        event_wait(1);
        event_clear_motions(event_get_player(0));
        event_play_action(event_get_player(0), &ev0065_amy_action_0,
                          &amy_texlist, 1.0F, EVENT_REPEAT, 1);
        event_create_player(2, e102_step, 140.0F, 0.0F, 43.0F, 0, 0xc000, 0);
        event_wait(1);
        event_clear_motions(event_get_player(2));
        event_play_action(event_get_player(2), &e102_slide_stand_action,
                          &e102_texlist, 0.5F, EVENT_REPEAT, 1);
        event_place_actor(&ev0065_bird, -100.0F, 5.5F, -5.5F, 0, 0, 0);
        event_wait(1);
        event_set_flags(ev0065_bird, EVENT_IGNORE_GROUND);
        event_wait(1);
        event_set_pos(ev0065_bird, event_get_player(0)->work->pos.x,
                      event_get_player(0)->work->pos.y,
                      event_get_player(0)->work->pos.z);
        /* the bird takes Amy's angles, here and below. the call passes
         * NJM_DEG_ANG(90) less her y. event_set_ang subtracts that from
         * NJM_DEG_ANG(90) again, so the bird's y is hers */
        event_set_ang(ev0065_bird, event_get_player(0)->work->ang.x,
                      NJM_DEG_ANG(90) - event_get_player(0)->work->ang.y,
                      event_get_player(0)->work->ang.z);
        event_play_action(ev0065_bird, &ev0065_bird_action_0,
                          &ev0065_ver1_wing_texlist, 1.0F, EVENT_REPEAT, 1);
        event_set_pos(event_get_player(2), 140.0F, 0.0F, 43.0F);
        event_set_ang(event_get_player(2), 0, 0xc000, 0);
        stream_request_music(MUSIC_E102);
        event_wait(150);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 100, -100.0F, 7.95F, -17.93F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 100, 0xf503, 0xff00, 0);
        event_wait(120);
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, -115.83F, 3.45F, -33.88F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0xff00, 0xc000, 0);
        event_camera_set_fov(EVENT_EASE_LINEAR, 1, 0x1c72);
        event_camera_set_pos(EVENT_EASE_LINEAR, 120, -115.83F, 3.45F, -31.88F);
        event_wait(90);
        event_look_at_task(event_get_player(0), event_get_player(2), 0.0F,
                           10.0F, 0.0F);
        event_voice_play(1414);
        event_wait(20);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 80, -115.83F, 3.45F, 49.12F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 80, 0xff00, 0xc000, 0);
        event_wait(100);
        event_camera_set_fov(EVENT_EASE_LINEAR, 1, 0x238e);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 0, 85.72F, 7.21F, 43.5F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0x0300, 0xc000, 0);
        event_camera_set_pos(EVENT_EASE_LINEAR, 60, 93.47F, 7.78F, 43.5F);
        event_wait(80);
        event_play_action(event_get_player(2), ev0065_e102_action_0,
                          &e102_texlist, 1.0F, 0, 16);
        event_wait_motions(event_get_player(2));
        event_set_ang(event_get_player(2), 0, 0x8000, 0);
        event_clear_motions(event_get_player(2));
        event_play_action(event_get_player(2), &e102_walk_action, &e102_texlist,
                          1.0F, EVENT_REPEAT, 16);
        event_run_to_speed(event_get_player(2), 135.0F, 0.0F, 10.0F, 0.75F,
                           0.06F);
        event_wait(60);
        event_run_to_speed(event_get_player(2), -40.0F, 0.0F, 10.0F, 0.75F,
                           0.06F);
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, 125.61F, 3.02F, 100.16F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0x0c00, 0x3600, 0);
        event_camera_set_pos(EVENT_EASE_LINEAR, 90, 137.28F, 3.02F, 53.6F);
        event_wait(90);
        event_camera_set_pos(EVENT_EASE_LINEAR, 150, 145.56F, 3.02F, 20.56F);
        event_clear_motions(event_get_player(0));
        event_play_action(event_get_player(0), &ev0065_amy_action_1,
                          &amy_texlist, 1.0F, EVENT_REPEAT, 1);
        event_wait(120);
        event_camera_set_fov(EVENT_EASE_LINEAR, 1, 0x3111);
        event_set_pos(event_get_player(2), -18.67F, 0.0F, 13.77F);
        event_set_ang(event_get_player(2), 0, 0xc000, 0);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 0, -97.01F, 16.35F, -85.84F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0xfee4, 0x829d, 0);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 300, -106.99F, 16.35F, -85.2F);
        event_run_to_speed(event_get_player(2), -100.0F, 0.0F, 20.0F, 0.75F,
                           0.06F);
        event_run_wait(event_get_player(2));
        event_play_action(event_get_player(2), ev0065_e102_action_0,
                          &e102_texlist, 1.0F, 0, 16);
        event_wait_motions(event_get_player(2));
        event_clear_motions(event_get_player(2));
        event_play_action(event_get_player(2), &e102_slide_stop_action,
                          &e102_texlist, 0.5F, 0, 16);
        event_play_action(event_get_player(2), &e102_slide_stand_action,
                          &e102_texlist, 0.5F, EVENT_REPEAT, 16);
        event_set_ang(event_get_player(2), 0, 0x8000, 0);
        event_wait(60);
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, -99.52F, 0.24F, -26.35F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0x12e4, 0xf5f3, 0);
        event_camera_set_pos(EVENT_EASE_LINEAR, 70, -101.45F, 0.24F, -26.84F);
        event_talk_stop(event_get_player(0));
        event_talk_start(event_get_player(0), TEXT_29);
        event_message_show(TEXT_1);
        event_voice_play(1416);
        event_wait(40);
        event_talk_stop(event_get_player(0));
        event_message_close();
        event_play_action(ev0065_bird, &ev0065_bird_action_1,
                          &ev0065_ver1_wing_texlist, 1.0F, 0, 0);
        event_wait(30);
        event_camera_set_fov(EVENT_EASE_LINEAR, 1, 0x1555);
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, -102.08F, 4.23F, -52.95F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0xfde4, 0x7ff3, 0);
        event_camera_set_pos(EVENT_EASE_LINEAR, 90, -102.08F, 16.21F, -52.38F);
        event_wait(90);
        event_voice_play(1418);
        event_message_wait(55, TEXT_2);
        event_message_close();
        event_camera_set_fov(EVENT_EASE_LINEAR, 1, 0x0e39);
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, -118.82F, 24.59F, 63.98F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0xf7e4, 0xf4f3, 0);
        event_play_action(event_get_player(0), &ev0065_amy_action_2,
                          &amy_texlist, 1.0F, 0, 0);
        event_play_action(ev0065_bird, &ev0065_bird_action_2,
                          &ev0065_ver1_wing_texlist, 1.0F, 0, 0);
        event_wait(21);
        event_play_action(event_get_player(0), &ev0065_amy_action_3,
                          &amy_texlist, 1.0F, EVENT_REPEAT, 0);
        event_play_action(ev0065_bird, &ev0065_bird_action_3,
                          &ev0065_ver1_wing_texlist, 1.0F, EVENT_REPEAT, 0);
        event_talk_stop(event_get_player(0));
        event_talk_start(event_get_player(0), TEXT_30);
        event_voice_play(1419);
        event_message_show(TEXT_3);
        event_wait(32);
        event_talk_stop(event_get_player(0));
        event_message_close();
        event_wait(10);
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, -100.11F, 2.06F, -27.07F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0x0ae4, 0x7ff3, 0);
        event_voice_play(1420);
        event_message_wait(60, TEXT_4);
        event_message_close();
        event_wait(20);
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, -115.2F, 22.9F, 44.16F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0xf5e4, 0xf2f3, 0);
        event_talk_stop(event_get_player(0));
        event_talk_start(event_get_player(0), TEXT_31);
        event_voice_play(1421);
        event_message_wait(45, TEXT_5);
        event_message_close();
        event_talk_stop(event_get_player(0));
        event_wait(10);
        event_camera_set_fov(EVENT_EASE_LINEAR, 1, 0x1555);
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, -128.35F, 2.34F, -44.91F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0x03e4, 0x95f3, 0);
        event_set_ang(event_get_player(0), 0, 0, 0);
        event_camera_set_pos(EVENT_EASE_LINEAR, 70, -127.49F, 2.34F, -45.43F);
        event_voice_play(1422);
        event_message_wait(30, TEXT_6);
        event_message_close();
        event_camera_set_pos(EVENT_EASE_LINEAR, 20, -119.13F, 1.76F, -57.38F);
        event_wait(20);
        event_camera_set_pos(EVENT_EASE_LINEAR, 300, -116.55F, 1.76F, -58.92F);
        event_wait(10);
        event_talk_start(event_get_player(0), TEXT_31);
        event_voice_play(1423);
        event_message_wait(60, TEXT_7);
        event_talk_stop(event_get_player(0));
        event_message_close();
        event_play_action(event_get_player(0), &ev0065_amy_action_4,
                          &amy_texlist, 1.0F, 0, 0);
        event_play_action(ev0065_bird, &ev0065_bird_action_4,
                          &ev0065_ver1_wing_texlist, 1.0F, 0, 0);
        event_wait(31);
        event_play_action(event_get_player(0), &ev0065_amy_action_5,
                          &amy_texlist, 1.0F, EVENT_REPEAT, 0);
        event_play_action(ev0065_bird, &ev0065_bird_action_5,
                          &ev0065_ver1_wing_texlist, 1.0F, EVENT_REPEAT, 0);
        event_talk_start(event_get_player(0), TEXT_32);
        event_voice_play(1424);
        event_message_wait(90, TEXT_8);
        event_talk_stop(event_get_player(0));
        event_message_close();
        event_camera_set_fov(EVENT_EASE_LINEAR, 1, 0x238e);
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, -108.49F, 13.74F, -2.05F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0x00e4, 0x93f3, 0);
        event_voice_play(1425);
        event_message_wait(40, TEXT_9);
        event_message_close();
        event_wait(40);
        event_camera_set_fov(EVENT_EASE_LINEAR, 1, 0x1c72);
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, -116.01F, 0.88F, -23.63F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0x0ae4, 0xd2f3, 0);
        event_talk_start(event_get_player(0), TEXT_31);
        event_voice_play(1426);
        event_message_wait(40, TEXT_10);
        event_talk_stop(event_get_player(0));
        event_message_close();
        event_camera_set_fov(EVENT_EASE_LINEAR, 60, 0x1555);
        event_wait(60);
        event_talk_start(event_get_player(0), TEXT_32);
        event_voice_play(1427);
        event_message_wait(90, TEXT_11);
        event_talk_stop(event_get_player(0));
        event_message_close();
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, -131.22F, 12.74F, 46.58F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0xfce4, 0xebf3, 0);
        event_wait(60);
        event_talk_start(event_get_player(0), TEXT_31);
        event_voice_play(1428);
        event_message_wait(60, TEXT_12);
        event_talk_stop(event_get_player(0));
        event_message_close();
        event_clear_motions(event_get_player(0));
        event_play_action(event_get_player(0), &ev0065_amy_action_6,
                          &amy_texlist, 1.0F, EVENT_REPEAT, 0);
        event_run_to_speed(event_get_player(0), -100.0F, 0.0F, -11.0F, 0.75F,
                           0.06F);
        event_follow(ev0065_bird, 0.0F, 0.0F, 0.0F, 50, event_get_player(0));
        event_camera_set_pos(EVENT_EASE_LINEAR, 80, -143.55F, 14.65F, 68.23F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 80, 0xfce4, 0xe5f3, 0);
        event_wait(20);
        event_look_clear(event_get_player(2));
        event_play_action(event_get_player(2), &e102_pull_action, &e102_texlist,
                          1.0F, EVENT_REPEAT, 16);
        event_set_pos(event_get_player(2), -100.0F, 0.0F, 20.0F);
        event_wait(2);
        event_set_pos(event_get_player(2), -100.0F, 0.0F, 20.5F);
        event_wait(2);
        event_set_pos(event_get_player(2), -100.0F, 0.0F, 21.0F);
        event_wait(2);
        event_set_pos(event_get_player(2), -100.0F, 0.0F, 21.5F);
        event_wait(2);
        event_set_pos(event_get_player(2), -100.0F, 0.0F, 22.0F);
        event_wait(2);
        event_set_pos(event_get_player(2), -100.0F, 0.0F, 22.5F);
        event_wait(2);
        event_set_pos(event_get_player(2), -100.0F, 0.0F, 23.0F);
        event_wait(2);
        event_set_pos(event_get_player(2), -100.0F, 0.0F, 23.5F);
        event_wait(2);
        event_set_pos(event_get_player(2), -100.0F, 0.0F, 24.0F);
        event_wait(2);
        event_set_pos(event_get_player(2), -100.0F, 0.0F, 24.5F);
        event_wait(2);
        event_set_pos(event_get_player(2), -100.0F, 0.0F, 25.0F);
        event_wait(2);
        event_set_pos(event_get_player(2), -100.0F, 0.0F, 25.5F);
        event_wait(2);
        event_set_pos(event_get_player(2), -100.0F, 0.0F, 26.0F);
        event_wait(2);
        event_set_pos(event_get_player(2), -100.0F, 0.0F, 26.5F);
        event_wait(2);
        event_set_pos(event_get_player(2), -100.0F, 0.0F, 27.0F);
        event_wait(2);
        event_set_pos(event_get_player(2), -100.0F, 0.0F, 27.5F);
        event_wait(2);
        event_set_pos(event_get_player(2), -100.0F, 0.0F, 28.0F);
        event_wait(2);
        event_play_action(event_get_player(0), &ev0065_amy_action_5,
                          &amy_texlist, 1.0F, EVENT_REPEAT, 0);
        event_look_at_task(event_get_player(0), event_get_player(2), 0.0F,
                           14.0F, 0.0F);
        event_set_pos(ev0065_bird, event_get_player(0)->work->pos.x,
                      event_get_player(0)->work->pos.y,
                      event_get_player(0)->work->pos.z);
        event_set_ang(ev0065_bird, event_get_player(0)->work->ang.x,
                      NJM_DEG_ANG(90) - event_get_player(0)->work->ang.y,
                      event_get_player(0)->work->ang.z);
        event_set_pos(event_get_player(2), -100.0F, 0.0F, 28.5F);
        event_wait(2);
        event_set_pos(event_get_player(2), -100.0F, 0.0F, 29.0F);
        event_wait(2);
        event_set_pos(event_get_player(2), -100.0F, 0.0F, 29.5F);
        event_wait(2);
        event_set_pos(event_get_player(2), -100.0F, 0.0F, 30.0F);
        event_wait(2);
        event_set_pos(event_get_player(2), -100.0F, 0.0F, 30.5F);
        event_wait(2);
        event_set_pos(event_get_player(2), -100.0F, 0.0F, 31.0F);
        event_play_action(event_get_player(2), &e102_slide_stand_action,
                          &e102_texlist, 1.0F, EVENT_REPEAT, 16);
        event_wait(45);
        event_talk_start(event_get_player(0), TEXT_33);
        event_voice_play(1429);
        event_message_wait(90, TEXT_13);
        event_talk_stop(event_get_player(0));
        event_message_close();
        event_wait(30);
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, -100.03F, 21.86F, -57.11F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0xf8e4, 0x7ff3, 0);
        event_wait(45);
        event_play_action(event_get_player(2), &e102_slide_stand_action,
                          &e102_texlist, 2.5F, EVENT_REPEAT, 0);
        /* each sound_play_for and sound_play_at_for call below takes an id of
         * its own, from EVENT_SOUND_ID up. no call then refreshes a sound an
         * earlier call started */
        sound_play_for(1216, EVENT_SOUND_ID, 1, 0, 40);
        event_voice_play(1430);
        event_message_wait(40, TEXT_14);
        event_message_close();
        event_play_action(event_get_player(2), &e102_slide_stand_action,
                          &e102_texlist, 1.0F, EVENT_REPEAT, 0);
        event_wait(30);
        event_voice_play(1431);
        event_play_action(event_get_player(2), &e102_slide_stand_action,
                          &e102_texlist, 2.5F, EVENT_REPEAT, 0);
        sound_play_for(1216, EVENT_SOUND_ID + 1, 1, 0, 120);
        event_message_show(TEXT_15);
        event_voice_wait();
        event_message_close();
        event_play_action(event_get_player(2), &e102_slide_stand_action,
                          &e102_texlist, 1.0F, EVENT_REPEAT, 0);
        event_wait(30);
        event_play_action(event_get_player(2), &e102_slide_stand_action,
                          &e102_texlist, 2.5F, EVENT_REPEAT, 0);
        event_voice_play(1432);
        sound_play_for(1216, EVENT_SOUND_ID + 2, 1, 0, 50);
        event_message_wait(40, TEXT_16);
        event_message_close();
        event_play_action(event_get_player(2), &e102_slide_stand_action,
                          &e102_texlist, 1.0F, EVENT_REPEAT, 0);
        event_wait(20);
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, -102.11F, 30.96F, 47.47F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0xebe4, 0xfcf3, 0);
        event_wait(30);
        event_talk_start(event_get_player(0), TEXT_34);
        event_voice_play(1433);
        event_message_wait(30, TEXT_17);
        event_talk_stop(event_get_player(0));
        event_talk_start(event_get_player(0), TEXT_35);
        event_voice_play(1434);
        event_message_wait(90, TEXT_18);
        event_talk_stop(event_get_player(0));
        event_message_close();
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, -110.56F, 12.99F, 3.68F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0xee0b, 0xe31a, 0);
        event_camera_set_pos(EVENT_EASE_LINEAR, 60, -104.08F, 8.3F, -3.87F);
        event_wait(30);
        event_play_action(ev0065_bird, &ev0065_bird_action_6,
                          &ev0065_ver1_wing_texlist, 1.0F, EVENT_REPEAT, 0);
        sound_play_for(1226, EVENT_SOUND_ID + 3, 1, 0, 120);
        event_wait(30);
        event_message_close();
        event_camera_set_fov(EVENT_EASE_LINEAR, 1, 0x3111);
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, -128.5F, 18.39F, -10.87F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0xf2e4, 0xc0f3, 0);
        event_play_action(ev0065_bird, &ev0065_bird_action_7,
                          &ev0065_ver1_wing_texlist, 1.0F, EVENT_REPEAT, 0);
        event_move(ev0065_bird, -100.0F, 0.0F, -11.0F,
                   event_get_player(2)->work->pos.x,
                   event_get_player(2)->work->pos.y + 17.0F,
                   event_get_player(2)->work->pos.z - 15.0F, 60);
        event_play_action(event_get_player(2), &e102_slide_stand_action,
                          &e102_texlist, 2.0F, EVENT_REPEAT, 0);
        event_talk_start(event_get_player(0), TEXT_36);
        event_voice_play(1435);
        event_message_show(TEXT_19);
        event_talk_stop(event_get_player(0));
        event_message_close();
        sound_play_for(1227, EVENT_SOUND_ID + 4, 1, 0, 240);
        event_camera_set_pos(EVENT_EASE_LINEAR, 60, -127.69F, 18.39F, 24.12F);
        event_wait(60);
        event_play_action(event_get_player(0), &amy_stand_action, &amy_texlist,
                          1.0F, EVENT_REPEAT, 0);
        event_wait(60);
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, -100.0F, 16.65F, 27.26F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0x03e4, 0, 0);
        event_camera_set_fov(EVENT_EASE_LINEAR, 60, 0x238e);
        event_wait(60);
        event_wait(30);
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, -91.66F, 17.67F, 15.83F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0xfbe4, 0x65f3, 0);
        event_play_action(event_get_player(2), &e102_slide_stand_action,
                          &e102_texlist, 3.0F, EVENT_REPEAT, 0);
        sound_play_for(1216, EVENT_SOUND_ID + 5, 1, 0, 150);
        event_camera_set_pos(EVENT_EASE_LINEAR, 90, -79.78F, 19.69F, -0.14F);
        event_wait(90);
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, -143.59F, 22.68F, 26.86F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0xf1e4, 0xbdf3, 0);
        event_camera_set_pos(EVENT_EASE_LINEAR, 180, -150.17F, 25.06F, 26.53F);
        event_wait(60);
        event_clear_motions(event_get_player(2));
        event_play_action(event_get_player(2), &e102_walk_action, &e102_texlist,
                          1.0F, EVENT_REPEAT, 0);
        event_run_to_speed(event_get_player(2), -123.0F, 0.0F, 31.0F, 0.75F,
                           0.06F);
        event_wait(30);
        event_set_ang(ev0065_bird, 0, 0xcb27, 0);
        event_camera_set_pos(EVENT_EASE_LINEAR, 180, -150.17F, 25.06F, 26.53F);
        sound_play_for(1224, EVENT_SOUND_ID + 6, 1, 0, 60);
        event_play_action(event_get_player(2), &e102_stand_action,
                          &e102_texlist, 0.3F, EVENT_REPEAT, 16);
        event_wait(60);
        event_voice_play(1436);
        event_message_wait(60, TEXT_20);
        event_message_close();
        event_camera_set_fov(EVENT_EASE_LINEAR, 1, 0x0e39);
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, -130.14F, 9.18F, 69.27F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0xfde4, 0x03f3, 0);
        event_camera_set_pos(EVENT_EASE_LINEAR, 20, -97.3F, 9.18F, 66.08F);
        event_wait(20);
        event_camera_set_pos(EVENT_EASE_LINEAR, 80, -94.91F, 9.18F, 65.85F);
        event_talk_start(event_get_player(0), TEXT_37);
        event_voice_play(1437);
        event_message_show(TEXT_21);
        event_wait(10);
        event_talk_stop(event_get_player(0));
        event_wait(50);
        event_message_close();
        event_camera_set_fov(EVENT_EASE_LINEAR, 1, 0x271c);
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, -145.76F, 3.59F, 41.21F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0x023a, 0xd65d, 0);
        event_camera_set_pos(EVENT_EASE_LINEAR, 50, -146.32F, 15.57F, 41.55F);
        event_clear_motions(event_get_player(2));
        event_play_action(event_get_player(2), &ev0065_e102_action_1,
                          &e102_texlist, 0.5F, 0, 32);
        event_wait(50);
        event_camera_set_pos(EVENT_EASE_LINEAR, 80, -146.32F, 20.0F, 41.59F);
        event_play_action(event_get_player(2), &ev0065_e102_action_2,
                          &e102_texlist, 1.0F, EVENT_REPEAT, 0);
        event_wait(30);
        sound_play_at(1223, 0, 0, 120, -123.0F, 0.0F, 31.0F);
        event_wait(15);
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, -111.76F, 2.42F, 10.19F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0x0370, 0xe667, 0);
        event_flags[FLAG_JDOOR_2] |= JSWITCH_PRESS;
        sound_play_at_for(1225, EVENT_SOUND_ID + 7, 1, 120, -100.0F, 0.1F,
                          -33.37F, 120);
        vibration_start(0, 7, 50, 3);
        event_camera_set_pos(EVENT_EASE_LINEAR, 120, -120.68F, 2.21F, 22.47F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 120, 0x0e70, 0xe667, 0);
        event_camera_set_fov(EVENT_EASE_LINEAR, 120, 0x3111);
        event_wait(120);
        event_camera_set_pos(EVENT_EASE_LINEAR, 270, -123.99F, 2.21F, 27.02F);
        event_wait(60);
        event_talk_start(event_get_player(0), TEXT_34);
        event_voice_play(1439);
        event_message_wait(60, TEXT_22);
        event_talk_stop(event_get_player(0));
        event_message_close();
        event_wait(30);
        event_camera_set_pos(EVENT_EASE_LINEAR, 120, -137.38F, 19.48F, 24.08F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 120, 0xf4e4, 0xbaf3, 0x0150);
        event_look_clear(event_get_player(0));
        event_clear_motions(event_get_player(0));
        event_play_action(event_get_player(0), &amy_run_action, &amy_texlist,
                          1.5F, EVENT_REPEAT, 32);
        event_run_to_speed(event_get_player(0), -74.0F, 0.0F, 15.0F, 0.75F,
                           0.06F);
        event_set_ang(ev0065_bird, 0, 0x4000, 0);
        event_wait(1);
        event_move(ev0065_bird, -100.0F, 17.0F, 16.0F, -74.0F, 12.0F, 17.0F,
                   80);
        event_wait(80);
        event_clear_motions(event_get_player(0));
        event_play_action(event_get_player(0), &amy_stand_action, &amy_texlist,
                          1.0F, EVENT_REPEAT, 1);
        event_set_ang(event_get_player(0), 0, 0xd44c, 0);
        event_look_at_task(event_get_player(0), event_get_player(2), 0.0F,
                           14.0F, 0.0F);
        event_move_stop(ev0065_bird);
        event_wait(1);
        event_set_ang(ev0065_bird, 0, 0xc000, 0);
        event_wait(30);
        event_voice_play(1440);
        event_message_wait(60, TEXT_23);
        event_wait(15);
        event_camera_set_pos(EVENT_EASE_LINEAR, 150, -139.29F, 20.02F, 23.84F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 150, 0xf4e4, 0xbaf3, 0x0150);
        event_wait(45);
        event_voice_play(1441);
        event_message_wait(120, TEXT_24);
        event_message_close();
        event_camera_set_fov(EVENT_EASE_LINEAR, 1, 0x1c72);
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, -87.57F, 3.9F, 9.86F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0x06e4, 0xa9f3, 0);
        event_camera_set_pos(EVENT_EASE_LINEAR, 250, -86.02F, 3.9F, 7.29F);
        event_wait(30);
        event_talk_start(event_get_player(0), TEXT_38);
        event_voice_play(1442);
        event_message_show(TEXT_25);
        event_voice_wait();
        event_talk_stop(event_get_player(0));
        event_talk_start(event_get_player(0), TEXT_39);
        event_voice_play(1443);
        event_message_wait(90, TEXT_26);
        event_talk_stop(event_get_player(0));
        event_message_close();
        event_wait(30);
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, -35.45F, 8.35F, 18.92F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0xfee4, 0x3ff3, 0);
        event_look_clear(event_get_player(0));
        event_camera_set_pos(EVENT_EASE_LINEAR, 300, -31.45F, 8.46F, 18.92F);
        event_talk_start(event_get_player(0), TEXT_40);
        event_voice_play(1444);
        event_message_wait(80, TEXT_27);
        event_talk_start(event_get_player(0), TEXT_32);
        event_voice_play(1445);
        event_message_wait(60, TEXT_28);
        event_talk_stop(event_get_player(0));
        event_message_close();
        event_wait(20);
        event_set_ang(ev0065_bird, 0, 0x4000, 0);
        event_wait(1);
        event_clear_motions(event_get_player(0));
        event_run_to_speed(event_get_player(0), -10.0F, 0.0F, 15.0F, 0.75F,
                           0.06F);
        event_follow(ev0065_bird, 0.0F, 12.0F, 2.0F, 200, event_get_player(0));
        event_play_action(event_get_player(0), &amy_run_action, &amy_texlist,
                          2.0F, EVENT_REPEAT, 16);
        event_wait(90);
        event_camera_set_fov(EVENT_EASE_LINEAR, 1, 0x3111);
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, -136.71F, 18.85F, 11.68F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0xf2e4, 0xc0f3, 0x0500);
        event_set_pos(event_get_player(0), -74.0F, 0.0F, 15.0F);
        event_set_ang(event_get_player(0), 0, 0x8000, 0);
        event_clear_motions(event_get_player(0));
        event_play_action(event_get_player(0), &amy_run_action, &amy_texlist,
                          2.0F, EVENT_REPEAT, 16);
        event_run_to_speed(event_get_player(0), 137.5F, 0.0F, 10.0F, 0.75F,
                           0.06F);
        event_camera_set_pos(EVENT_EASE_LINEAR, 80, -136.35F, 18.85F, 26.67F);
        event_wait(110);
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, -104.83F, 11.15F, 4.3F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0xffe4, 0x56f3, 0);
        event_camera_set_pos(EVENT_EASE_LINEAR, 30, -99.5F, 11.15F, 12.77F);
        event_wait(30);
        break;
    case EVENT_END:
        event_move_stop_all();
        stream_stop_music();
        event_reset_player(0);
        event_set_pos(event_get_player(0), 50.0F, 0.0F, 20.0F);
        event_set_ang(event_get_player(0), 0, 0x4000, 0);
        event_kill_task(&ev0065_bird);
        event_kill_player(2);
        event_camera_release();
        event_pads_on();
        break;
    case EVENT_UNLOAD:
        break;
    }
}
#else
void ev0065_script(int phase)
{
    switch (phase) {
    case EVENT_LOAD:
        break;
    case EVENT_PLAY:
        event_camera_take();
        event_pads_off();
        event_take_control();
        event_wait(1);
        event_reset_player(0);
        sound_load_file("e_00bf.mlt");
        event_camera_set_pos(EVENT_EASE_SMOOTH, 0, 100.2F, 24.2F, 72.55F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0xff00, 0xff00, 0);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 120, -100.0F, 24.2F, 72.55F);
        event_set_pos(event_get_player(0), -100.0F, 0.0F, -33.37F);
        event_set_ang(event_get_player(0), 0, 0xf215, 0);
        event_wait(1);
        event_clear_motions(event_get_player(0));
        event_play_action(event_get_player(0), &ev0065_amy_action_0,
                          &amy_texlist, 1.0F, EVENT_REPEAT, 1);
        event_create_player(2, e102_step, 140.0F, 0.0F, 43.0F, 0, 0xc000, 0);
        event_wait(1);
        event_clear_motions(event_get_player(2));
        event_play_action(event_get_player(2), &e102_slide_stand_action,
                          &e102_texlist, 0.5F, EVENT_REPEAT, 1);
        ev0065_bird = event_bird_create();
        event_set_pos(ev0065_bird, -100.0F, 5.5F, -5.5F);
        event_set_ang(ev0065_bird, 0, 0, 0);
        event_wait(1);
        event_set_flags(ev0065_bird, EVENT_IGNORE_GROUND);
        event_wait(1);
        event_set_pos(ev0065_bird, event_get_player(0)->work->pos.x,
                      event_get_player(0)->work->pos.y,
                      event_get_player(0)->work->pos.z);
        /* the bird takes Amy's angles, here and below. the call passes
         * NJM_DEG_ANG(90) less her y. event_set_ang subtracts that from
         * NJM_DEG_ANG(90) again, so the bird's y is hers */
        event_set_ang(ev0065_bird, event_get_player(0)->work->ang.x,
                      NJM_DEG_ANG(90) - event_get_player(0)->work->ang.y,
                      event_get_player(0)->work->ang.z);
        event_play_action(ev0065_bird, &ev0065_bird_action_0,
                          &ev0065_ver1_wing_texlist, 1.0F, EVENT_REPEAT, 1);
        event_set_pos(event_get_player(2), 140.0F, 0.0F, 43.0F);
        event_set_ang(event_get_player(2), 0, 0xc000, 0);
        stream_request_music(MUSIC_E102);
        event_wait(150);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 100, -100.0F, 7.95F, -17.93F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 100, 0xf503, 0xff00, 0);
        event_wait(120);
        event_voice_play(885);
        event_message_show(ev0065_messages[text_language][0]);
        event_voice_wait();
        event_message_close();
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, -115.83F, 3.45F, -33.88F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0xff00, 0xc000, 0);
        event_camera_set_fov(EVENT_EASE_LINEAR, 1, 0x1c72);
        event_camera_set_pos(EVENT_EASE_LINEAR, 120, -115.83F, 3.45F, -31.88F);
        event_wait(90);
        event_look_at_task(event_get_player(0), event_get_player(2), 0.0F,
                           10.0F, 0.0F);
        event_wait(20);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 80, -115.83F, 3.45F, 49.12F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 80, 0xff00, 0xc000, 0);
        event_wait(100);
        event_camera_set_fov(EVENT_EASE_LINEAR, 1, 0x238e);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 0, 85.72F, 7.21F, 43.5F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0x0300, 0xc000, 0);
        event_camera_set_pos(EVENT_EASE_LINEAR, 60, 93.47F, 7.78F, 43.5F);
        event_wait(80);
        event_play_action(event_get_player(2), ev0065_e102_action_0,
                          &e102_texlist, 1.0F, 0, 16);
        event_wait_motions(event_get_player(2));
        event_set_ang(event_get_player(2), 0, 0x8000, 0);
        event_clear_motions(event_get_player(2));
        event_play_action(event_get_player(2), &e102_walk_action, &e102_texlist,
                          1.0F, EVENT_REPEAT, 16);
        event_run_to_speed(event_get_player(2), 135.0F, 0.0F, 10.0F, 0.75F,
                           0.06F);
        event_wait(60);
        event_run_to_speed(event_get_player(2), -40.0F, 0.0F, 10.0F, 0.75F,
                           0.06F);
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, 125.61F, 3.02F, 100.16F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0x0c00, 0x3600, 0);
        event_camera_set_pos(EVENT_EASE_LINEAR, 90, 137.28F, 3.02F, 53.6F);
        event_wait(90);
        event_camera_set_pos(EVENT_EASE_LINEAR, 150, 145.56F, 3.02F, 20.56F);
        event_clear_motions(event_get_player(0));
        event_play_action(event_get_player(0), &ev0065_amy_action_1,
                          &amy_texlist, 1.0F, EVENT_REPEAT, 1);
        event_wait(120);
        event_camera_set_fov(EVENT_EASE_LINEAR, 1, 0x3111);
        event_set_pos(event_get_player(2), -18.67F, 0.0F, 13.77F);
        event_set_ang(event_get_player(2), 0, 0xc000, 0);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 0, -97.01F, 16.35F, -85.84F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0xfee4, 0x829d, 0);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 300, -106.99F, 16.35F, -85.2F);
        event_run_to_speed(event_get_player(2), -100.0F, 0.0F, 20.0F, 0.75F,
                           0.06F);
        event_run_wait(event_get_player(2));
        event_play_action(event_get_player(2), ev0065_e102_action_0,
                          &e102_texlist, 1.0F, 0, 16);
        event_wait_motions(event_get_player(2));
        event_clear_motions(event_get_player(2));
        event_play_action(event_get_player(2), &e102_slide_stop_action,
                          &e102_texlist, 0.5F, 0, 16);
        event_play_action(event_get_player(2), &e102_slide_stand_action,
                          &e102_texlist, 0.5F, EVENT_REPEAT, 16);
        event_set_ang(event_get_player(2), 0, 0x8000, 0);
        event_wait(60);
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, -99.52F, 0.24F, -26.35F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0x12e4, 0xf5f3, 0);
        event_camera_set_pos(EVENT_EASE_LINEAR, 70, -101.45F, 0.24F, -26.84F);
        event_talk_stop(event_get_player(0));
        event_talk_start(event_get_player(0), TEXT_29);
        event_message_show(ev0065_messages[text_language][1]);
        event_voice_play(886);
        event_wait(40);
        event_talk_stop(event_get_player(0));
        event_message_close();
        event_play_action(ev0065_bird, &ev0065_bird_action_1,
                          &ev0065_ver1_wing_texlist, 1.0F, 0, 0);
        event_wait(30);
        event_camera_set_fov(EVENT_EASE_LINEAR, 1, 0x1555);
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, -102.08F, 4.23F, -52.95F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0xfde4, 0x7ff3, 0);
        event_camera_set_pos(EVENT_EASE_LINEAR, 90, -102.08F, 16.21F, -52.38F);
        event_wait(90);
        event_voice_play(887);
        event_message_wait(55, ev0065_messages[text_language][2]);
        event_message_close();
        event_camera_set_fov(EVENT_EASE_LINEAR, 1, 0x0e39);
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, -118.82F, 24.59F, 63.98F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0xf7e4, 0xf4f3, 0);
        event_play_action(event_get_player(0), &ev0065_amy_action_2,
                          &amy_texlist, 1.0F, 0, 0);
        event_play_action(ev0065_bird, &ev0065_bird_action_2,
                          &ev0065_ver1_wing_texlist, 1.0F, 0, 0);
        event_wait(21);
        event_play_action(event_get_player(0), &ev0065_amy_action_3,
                          &amy_texlist, 1.0F, EVENT_REPEAT, 0);
        event_play_action(ev0065_bird, &ev0065_bird_action_3,
                          &ev0065_ver1_wing_texlist, 1.0F, EVENT_REPEAT, 0);
        event_talk_stop(event_get_player(0));
        event_talk_start(event_get_player(0), TEXT_30);
        event_voice_play(888);
        event_message_show(ev0065_messages[text_language][3]);
        event_wait(32);
        event_talk_stop(event_get_player(0));
        event_message_close();
        event_wait(10);
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, -100.11F, 2.06F, -27.07F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0x0ae4, 0x7ff3, 0);
        event_voice_play(889);
        event_message_wait(60, ev0065_messages[text_language][4]);
        event_message_close();
        event_wait(20);
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, -115.2F, 22.9F, 44.16F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0xf5e4, 0xf2f3, 0);
        event_talk_stop(event_get_player(0));
        event_talk_start(event_get_player(0), TEXT_31);
        event_voice_play(890);
        event_message_wait(45, ev0065_messages[text_language][5]);
        event_message_close();
        event_talk_stop(event_get_player(0));
        event_wait(10);
        event_camera_set_fov(EVENT_EASE_LINEAR, 1, 0x1555);
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, -128.35F, 2.34F, -44.91F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0x03e4, 0x95f3, 0);
        event_set_ang(event_get_player(0), 0, 0, 0);
        event_camera_set_pos(EVENT_EASE_LINEAR, 70, -127.49F, 2.34F, -45.43F);
        event_voice_play(891);
        event_message_wait(30, ev0065_messages[text_language][6]);
        event_message_close();
        event_camera_set_pos(EVENT_EASE_LINEAR, 20, -119.13F, 1.76F, -57.38F);
        event_wait(20);
        event_camera_set_pos(EVENT_EASE_LINEAR, 300, -116.55F, 1.76F, -58.92F);
        event_wait(10);
        event_talk_start(event_get_player(0), TEXT_31);
        event_voice_play(892);
        event_message_wait(60, ev0065_messages[text_language][7]);
        event_talk_stop(event_get_player(0));
        event_message_close();
        event_play_action(event_get_player(0), &ev0065_amy_action_4,
                          &amy_texlist, 1.0F, 0, 0);
        event_play_action(ev0065_bird, &ev0065_bird_action_4,
                          &ev0065_ver1_wing_texlist, 1.0F, 0, 0);
        event_wait(31);
        event_play_action(event_get_player(0), &ev0065_amy_action_5,
                          &amy_texlist, 1.0F, EVENT_REPEAT, 0);
        event_play_action(ev0065_bird, &ev0065_bird_action_5,
                          &ev0065_ver1_wing_texlist, 1.0F, EVENT_REPEAT, 0);
        event_talk_start(event_get_player(0), TEXT_32);
        event_voice_play(893);
        event_message_wait(90, ev0065_messages[text_language][8]);
        event_talk_stop(event_get_player(0));
        event_message_close();
        event_camera_set_fov(EVENT_EASE_LINEAR, 1, 0x238e);
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, -108.49F, 13.74F, -2.05F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0x00e4, 0x93f3, 0);
        event_voice_play(894);
        event_message_wait(40, ev0065_messages[text_language][9]);
        event_message_close();
        event_wait(40);
        event_camera_set_fov(EVENT_EASE_LINEAR, 1, 0x1c72);
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, -116.01F, 0.88F, -23.63F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0x0ae4, 0xd2f3, 0);
        event_talk_start(event_get_player(0), TEXT_31);
        event_voice_play(895);
        event_message_wait(40, ev0065_messages[text_language][10]);
        event_talk_stop(event_get_player(0));
        event_message_close();
        event_camera_set_fov(EVENT_EASE_LINEAR, 60, 0x1555);
        event_wait(60);
        event_talk_start(event_get_player(0), TEXT_32);
        event_voice_play(896);
        event_message_wait(90, ev0065_messages[text_language][11]);
        event_talk_stop(event_get_player(0));
        event_message_close();
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, -131.22F, 12.74F, 46.58F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0xfce4, 0xebf3, 0);
        event_wait(60);
        event_talk_start(event_get_player(0), TEXT_31);
        event_voice_play(897);
        event_message_wait(60, ev0065_messages[text_language][12]);
        event_talk_stop(event_get_player(0));
        event_message_close();
        event_clear_motions(event_get_player(0));
        event_play_action(event_get_player(0), &ev0065_amy_action_6,
                          &amy_texlist, 1.0F, EVENT_REPEAT, 0);
        event_run_to_speed(event_get_player(0), -100.0F, 0.0F, -11.0F, 0.75F,
                           0.06F);
        event_follow(ev0065_bird, 0.0F, 0.0F, 0.0F, 50, event_get_player(0));
        event_camera_set_pos(EVENT_EASE_LINEAR, 80, -143.55F, 14.65F, 68.23F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 80, 0xfce4, 0xe5f3, 0);
        event_wait(20);
        event_look_clear(event_get_player(2));
        event_play_action(event_get_player(2), &e102_pull_action, &e102_texlist,
                          1.0F, EVENT_REPEAT, 16);
        event_set_pos(event_get_player(2), -100.0F, 0.0F, 20.0F);
        event_wait(2);
        event_set_pos(event_get_player(2), -100.0F, 0.0F, 20.5F);
        event_wait(2);
        event_set_pos(event_get_player(2), -100.0F, 0.0F, 21.0F);
        event_wait(2);
        event_set_pos(event_get_player(2), -100.0F, 0.0F, 21.5F);
        event_wait(2);
        event_set_pos(event_get_player(2), -100.0F, 0.0F, 22.0F);
        event_wait(2);
        event_set_pos(event_get_player(2), -100.0F, 0.0F, 22.5F);
        event_wait(2);
        event_set_pos(event_get_player(2), -100.0F, 0.0F, 23.0F);
        event_wait(2);
        event_set_pos(event_get_player(2), -100.0F, 0.0F, 23.5F);
        event_wait(2);
        event_set_pos(event_get_player(2), -100.0F, 0.0F, 24.0F);
        event_wait(2);
        event_set_pos(event_get_player(2), -100.0F, 0.0F, 24.5F);
        event_wait(2);
        event_set_pos(event_get_player(2), -100.0F, 0.0F, 25.0F);
        event_wait(2);
        event_set_pos(event_get_player(2), -100.0F, 0.0F, 25.5F);
        event_wait(2);
        event_set_pos(event_get_player(2), -100.0F, 0.0F, 26.0F);
        event_wait(2);
        event_set_pos(event_get_player(2), -100.0F, 0.0F, 26.5F);
        event_wait(2);
        event_set_pos(event_get_player(2), -100.0F, 0.0F, 27.0F);
        event_wait(2);
        event_set_pos(event_get_player(2), -100.0F, 0.0F, 27.5F);
        event_wait(2);
        event_set_pos(event_get_player(2), -100.0F, 0.0F, 28.0F);
        event_wait(2);
        event_play_action(event_get_player(0), &ev0065_amy_action_5,
                          &amy_texlist, 1.0F, EVENT_REPEAT, 0);
        event_look_at_task(event_get_player(0), event_get_player(2), 0.0F,
                           14.0F, 0.0F);
        event_set_pos(ev0065_bird, event_get_player(0)->work->pos.x,
                      event_get_player(0)->work->pos.y,
                      event_get_player(0)->work->pos.z);
        event_set_ang(ev0065_bird, event_get_player(0)->work->ang.x,
                      NJM_DEG_ANG(90) - event_get_player(0)->work->ang.y,
                      event_get_player(0)->work->ang.z);
        event_set_pos(event_get_player(2), -100.0F, 0.0F, 28.5F);
        event_wait(2);
        event_set_pos(event_get_player(2), -100.0F, 0.0F, 29.0F);
        event_wait(2);
        event_set_pos(event_get_player(2), -100.0F, 0.0F, 29.5F);
        event_wait(2);
        event_set_pos(event_get_player(2), -100.0F, 0.0F, 30.0F);
        event_wait(2);
        event_set_pos(event_get_player(2), -100.0F, 0.0F, 30.5F);
        event_wait(2);
        event_set_pos(event_get_player(2), -100.0F, 0.0F, 31.0F);
        event_play_action(event_get_player(2), &e102_slide_stand_action,
                          &e102_texlist, 1.0F, EVENT_REPEAT, 16);
        event_wait(45);
        event_talk_start(event_get_player(0), TEXT_33);
        event_voice_play(898);
        event_message_wait(90, ev0065_messages[text_language][13]);
        event_talk_stop(event_get_player(0));
        event_message_close();
        event_wait(30);
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, -100.03F, 21.86F, -57.11F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0xf8e4, 0x7ff3, 0);
        event_wait(45);
        event_play_action(event_get_player(2), &e102_slide_stand_action,
                          &e102_texlist, 2.5F, EVENT_REPEAT, 0);
        /* each sound_play_for and sound_play_at_for call below takes an id of
         * its own, from EVENT_SOUND_ID up. no call then refreshes a sound an
         * earlier call started */
        sound_play_for(1216, EVENT_SOUND_ID, 1, 0, 40);
        event_voice_play(899);
        event_message_wait(40, ev0065_messages[text_language][14]);
        event_message_close();
        event_play_action(event_get_player(2), &e102_slide_stand_action,
                          &e102_texlist, 1.0F, EVENT_REPEAT, 0);
        event_wait(30);
        event_voice_play(900);
        event_play_action(event_get_player(2), &e102_slide_stand_action,
                          &e102_texlist, 2.5F, EVENT_REPEAT, 0);
        sound_play_for(1216, EVENT_SOUND_ID + 1, 1, 0, 120);
        event_message_show(ev0065_messages[text_language][15]);
        event_voice_wait();
        event_message_close();
        event_play_action(event_get_player(2), &e102_slide_stand_action,
                          &e102_texlist, 1.0F, EVENT_REPEAT, 0);
        event_wait(30);
        event_play_action(event_get_player(2), &e102_slide_stand_action,
                          &e102_texlist, 2.5F, EVENT_REPEAT, 0);
        event_voice_play(901);
        sound_play_for(1216, EVENT_SOUND_ID + 2, 1, 0, 50);
        event_message_wait(40, ev0065_messages[text_language][16]);
        event_message_close();
        event_play_action(event_get_player(2), &e102_slide_stand_action,
                          &e102_texlist, 1.0F, EVENT_REPEAT, 0);
        event_wait(20);
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, -102.11F, 30.96F, 47.47F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0xebe4, 0xfcf3, 0);
        event_wait(30);
        event_talk_start(event_get_player(0), TEXT_34);
        event_voice_play(902);
        event_message_wait(30, ev0065_messages[text_language][17]);
        event_talk_stop(event_get_player(0));
        event_talk_start(event_get_player(0), TEXT_35);
        event_voice_play(903);
        event_message_wait(90, ev0065_messages[text_language][18]);
        event_talk_stop(event_get_player(0));
        event_message_close();
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, -110.56F, 12.99F, 3.68F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0xee0b, 0xe31a, 0);
        event_camera_set_pos(EVENT_EASE_LINEAR, 60, -104.08F, 8.3F, -3.87F);
        event_wait(30);
        event_play_action(ev0065_bird, &ev0065_bird_action_6,
                          &ev0065_ver1_wing_texlist, 1.0F, EVENT_REPEAT, 0);
        sound_play_for(1226, EVENT_SOUND_ID + 3, 1, 0, 120);
        event_wait(30);
        event_message_close();
        event_camera_set_fov(EVENT_EASE_LINEAR, 1, 0x3111);
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, -128.5F, 18.39F, -10.87F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0xf2e4, 0xc0f3, 0);
        event_play_action(ev0065_bird, &ev0065_bird_action_7,
                          &ev0065_ver1_wing_texlist, 1.0F, EVENT_REPEAT, 0);
        event_move(ev0065_bird, -100.0F, 0.0F, -11.0F,
                   event_get_player(2)->work->pos.x,
                   event_get_player(2)->work->pos.y + 17.0F,
                   event_get_player(2)->work->pos.z - 15.0F, 60);
        event_play_action(event_get_player(2), &e102_slide_stand_action,
                          &e102_texlist, 2.0F, EVENT_REPEAT, 0);
        event_talk_start(event_get_player(0), TEXT_36);
        event_voice_play(904);
        event_message_show(ev0065_messages[text_language][19]);
        event_talk_stop(event_get_player(0));
        event_voice_wait();
        event_message_close();
        sound_play_for(1227, EVENT_SOUND_ID + 4, 1, 0, 240);
        event_camera_set_pos(EVENT_EASE_LINEAR, 60, -127.69F, 18.39F, 24.12F);
        event_wait(60);
        event_play_action(event_get_player(0), &amy_stand_action, &amy_texlist,
                          1.0F, EVENT_REPEAT, 0);
        event_wait(60);
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, -100.0F, 16.65F, 27.26F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0x03e4, 0, 0);
        event_camera_set_fov(EVENT_EASE_LINEAR, 60, 0x238e);
        event_wait(60);
        event_wait(30);
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, -91.66F, 17.67F, 15.83F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0xfbe4, 0x65f3, 0);
        event_play_action(event_get_player(2), &e102_slide_stand_action,
                          &e102_texlist, 3.0F, EVENT_REPEAT, 0);
        sound_play_for(1216, EVENT_SOUND_ID + 5, 1, 0, 150);
        event_camera_set_pos(EVENT_EASE_LINEAR, 90, -79.78F, 19.69F, -0.14F);
        event_wait(90);
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, -143.59F, 22.68F, 26.86F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0xf1e4, 0xbdf3, 0);
        event_camera_set_pos(EVENT_EASE_LINEAR, 180, -150.17F, 25.06F, 26.53F);
        event_wait(60);
        event_clear_motions(event_get_player(2));
        event_play_action(event_get_player(2), &e102_walk_action, &e102_texlist,
                          1.0F, EVENT_REPEAT, 0);
        /* @hack redundant: the call again, never run, which SHC 5.1 counts when
         * it deals registers: event_voice_play's address then goes to R8 (MOV.L
         * at 0x0cb80280), as in the image; without it, 470 of 4410 words differ
         */
        if (0) {
            event_play_action(event_get_player(2), &e102_walk_action,
                              &e102_texlist, 1.0F, EVENT_REPEAT, 0);
        }
        event_run_to_speed(event_get_player(2), -123.0F, 0.0F, 31.0F, 0.75F,
                           0.06F);
        event_wait(30);
        event_set_ang(ev0065_bird, 0, 0xcb27, 0);
        event_camera_set_pos(EVENT_EASE_LINEAR, 180, -150.17F, 25.06F, 26.53F);
        sound_play_for(1224, EVENT_SOUND_ID + 6, 1, 0, 60);
        event_play_action(event_get_player(2), &e102_stand_action,
                          &e102_texlist, 0.3F, EVENT_REPEAT, 16);
        event_wait(60);
        event_voice_play(905);
        event_message_wait(60, ev0065_messages[text_language][20]);
        event_message_close();
        event_camera_set_fov(EVENT_EASE_LINEAR, 1, 0x0e39);
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, -130.14F, 9.18F, 69.27F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0xfde4, 0x03f3, 0);
        event_camera_set_pos(EVENT_EASE_LINEAR, 20, -97.3F, 9.18F, 66.08F);
        event_wait(20);
        event_camera_set_pos(EVENT_EASE_LINEAR, 80, -94.91F, 9.18F, 65.85F);
        event_talk_start(event_get_player(0), TEXT_37);
        event_voice_play(906);
        event_message_show(ev0065_messages[text_language][21]);
        event_wait(10);
        event_talk_stop(event_get_player(0));
        event_wait(50);
        event_message_close();
        event_camera_set_fov(EVENT_EASE_LINEAR, 1, 0x271c);
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, -145.76F, 3.59F, 41.21F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0x023a, 0xd65d, 0);
        event_camera_set_pos(EVENT_EASE_LINEAR, 50, -146.32F, 15.57F, 41.55F);
        event_clear_motions(event_get_player(2));
        event_play_action(event_get_player(2), &ev0065_e102_action_1,
                          &e102_texlist, 0.5F, 0, 32);
        event_wait(50);
        event_camera_set_pos(EVENT_EASE_LINEAR, 80, -146.32F, 20.0F, 41.59F);
        event_play_action(event_get_player(2), &ev0065_e102_action_2,
                          &e102_texlist, 1.0F, EVENT_REPEAT, 0);
        event_wait(30);
        sound_play_at(1223, 0, 0, 120, -123.0F, 0.0F, 31.0F);
        event_wait(15);
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, -111.76F, 2.42F, 10.19F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0x0370, 0xe667, 0);
        event_flags[FLAG_JDOOR_2] |= JSWITCH_PRESS;
        sound_play_at_for(1225, EVENT_SOUND_ID + 7, 1, 120, -100.0F, 0.1F,
                          -33.37F, 120);
        vibration_start(0, 7, 50, 3);
        event_camera_set_pos(EVENT_EASE_LINEAR, 120, -120.68F, 2.21F, 22.47F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 120, 0x0e70, 0xe667, 0);
        event_camera_set_fov(EVENT_EASE_LINEAR, 120, 0x3111);
        event_wait(120);
        event_camera_set_pos(EVENT_EASE_LINEAR, 270, -123.99F, 2.21F, 27.02F);
        event_wait(60);
        event_talk_start(event_get_player(0), TEXT_34);
        event_voice_play(907);
        event_message_wait(60, ev0065_messages[text_language][22]);
        event_talk_stop(event_get_player(0));
        event_message_close();
        event_wait(30);
        event_camera_set_pos(EVENT_EASE_LINEAR, 120, -137.38F, 19.48F, 24.08F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 120, 0xf4e4, 0xbaf3, 0x0150);
        event_look_clear(event_get_player(0));
        event_clear_motions(event_get_player(0));
        event_play_action(event_get_player(0), &amy_run_action, &amy_texlist,
                          1.5F, EVENT_REPEAT, 32);
        event_run_to_speed(event_get_player(0), -74.0F, 0.0F, 15.0F, 0.75F,
                           0.06F);
        event_set_ang(ev0065_bird, 0, 0x4000, 0);
        event_wait(1);
        event_move(ev0065_bird, -100.0F, 17.0F, 16.0F, -74.0F, 12.0F, 17.0F,
                   80);
        event_wait(80);
        event_clear_motions(event_get_player(0));
        event_play_action(event_get_player(0), &amy_stand_action, &amy_texlist,
                          1.0F, EVENT_REPEAT, 1);
        event_set_ang(event_get_player(0), 0, 0xd44c, 0);
        event_look_at_task(event_get_player(0), event_get_player(2), 0.0F,
                           14.0F, 0.0F);
        event_move_stop(ev0065_bird);
        event_wait(1);
        event_set_ang(ev0065_bird, 0, 0xc000, 0);
        event_wait(30);
        event_voice_play(908);
        event_message_wait(60, ev0065_messages[text_language][23]);
        event_wait(15);
        event_camera_set_pos(EVENT_EASE_LINEAR, 150, -139.29F, 20.02F, 23.84F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 150, 0xf4e4, 0xbaf3, 0x0150);
        event_wait(45);
        event_voice_play(909);
        event_message_wait(120, ev0065_messages[text_language][24]);
        event_message_close();
        event_camera_set_fov(EVENT_EASE_LINEAR, 1, 0x1c72);
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, -87.57F, 3.9F, 9.86F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0x06e4, 0xa9f3, 0);
        event_camera_set_pos(EVENT_EASE_LINEAR, 250, -86.02F, 3.9F, 7.29F);
        event_wait(30);
        event_talk_start(event_get_player(0), TEXT_38);
        event_voice_play(910);
        event_message_show(ev0065_messages[text_language][25]);
        event_voice_wait();
        event_talk_stop(event_get_player(0));
        event_talk_start(event_get_player(0), TEXT_39);
        event_voice_play(911);
        event_message_wait(90, ev0065_messages[text_language][26]);
        event_talk_stop(event_get_player(0));
        event_message_close();
        event_wait(30);
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, -35.45F, 8.35F, 18.92F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0xfee4, 0x3ff3, 0);
        event_look_clear(event_get_player(0));
        event_camera_set_pos(EVENT_EASE_LINEAR, 300, -31.45F, 8.46F, 18.92F);
        event_talk_start(event_get_player(0), TEXT_40);
        event_voice_play(912);
        event_message_wait(80, ev0065_messages[text_language][27]);
        event_talk_start(event_get_player(0), TEXT_32);
        /* @hack redundant: an empty test that never runs, which has SHC 5.1 pop
         * the call's stack arguments (ADD #112,R15 at 0x0cb81e9e) before the
         * JSR @R14, as the image does; without it, 121 of 4410 words differ */
        if (0) {
        }
        event_voice_play(913);
        event_message_wait(60, ev0065_messages[text_language][28]);
        event_talk_stop(event_get_player(0));
        event_message_close();
        event_wait(20);
        event_set_ang(ev0065_bird, 0, 0x4000, 0);
        event_wait(1);
        event_clear_motions(event_get_player(0));
        event_run_to_speed(event_get_player(0), -10.0F, 0.0F, 15.0F, 0.75F,
                           0.06F);
        event_follow(ev0065_bird, 0.0F, 12.0F, 2.0F, 200, event_get_player(0));
        event_play_action(event_get_player(0), &amy_run_action, &amy_texlist,
                          2.0F, EVENT_REPEAT, 16);
        event_wait(90);
        event_camera_set_fov(EVENT_EASE_LINEAR, 1, 0x3111);
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, -136.71F, 18.85F, 11.68F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0xf2e4, 0xc0f3, 0x0500);
        event_set_pos(event_get_player(0), -74.0F, 0.0F, 15.0F);
        event_set_ang(event_get_player(0), 0, 0x8000, 0);
        event_clear_motions(event_get_player(0));
        event_play_action(event_get_player(0), &amy_run_action, &amy_texlist,
                          2.0F, EVENT_REPEAT, 16);
        event_run_to_speed(event_get_player(0), 137.5F, 0.0F, 10.0F, 0.75F,
                           0.06F);
        event_camera_set_pos(EVENT_EASE_LINEAR, 80, -136.35F, 18.85F, 26.67F);
        event_wait(110);
        event_camera_set_pos(EVENT_EASE_LINEAR, 0, -104.83F, 11.15F, 4.3F);
        event_camera_set_ang(EVENT_EASE_LINEAR, 0, 0xffe4, 0x56f3, 0);
        event_camera_set_pos(EVENT_EASE_LINEAR, 30, -99.5F, 11.15F, 12.77F);
        event_wait(30);
        break;
    case EVENT_END:
        event_move_stop_all();
        stream_stop_music();
        event_reset_player(0);
        event_set_pos(event_get_player(0), 50.0F, 0.0F, 20.0F);
        event_set_ang(event_get_player(0), 0, 0x4000, 0);
        event_kill_task(&ev0065_bird);
        event_kill_player(2);
        event_camera_release();
        event_pads_on();
        break;
    case EVENT_UNLOAD:
        break;
    }
}
#endif

struct texture_pvm ev0065_textures[] = {
    {"VER1_WING", &ev0065_ver1_wing_texlist},
    {"VER2_WING", &ev0065_ver2_wing_texlist},
    {"E102", &e102_texlist},
    {NULL, NULL},
};
