/* EV0045, Tails' story: Tails meets Tikal in the past. she recites an old
 * saying of the seven Chaos */
#include <ninja.h>

#include "ev0045/script.h"
#include "ev0045/tikal_action_3.h"
#include "event/event.h"
#include "event/play.h"
#include "player/textures.h"
#include "shared/sound.h"
#include "shared/white.h"
#include "sound/sound.h"
#include "sound/stream.h"
#if REGION > REGION_JAPAN
#include "system/language.h"
#endif
#include "system/texture.h"
#include "tikal_prog/tikal.h"

#define TEXT_1_LENGTH 30
#define TEXT_2_LENGTH 38
#define TEXT_3_LENGTH 17
#define TEXT_4_LENGTH 7
#define TEXT_5_LENGTH 63
#define TEXT_6_LENGTH 43
#define TEXT_7_LENGTH 30
#define TEXT_8_LENGTH 38
#define TEXT_9_LENGTH 38
#define TEXT_10_LENGTH 53
#define TEXT_11_LENGTH 40
#define TEXT_12_LENGTH 27
#define TEXT_13_LENGTH 13
#define TEXT_14_LENGTH 32
#define TEXT_15_LENGTH 44
#if REGION <= REGION_JAPAN
#define TEXT_16_LENGTH 6
#define TEXT_17_LENGTH 4
#define TEXT_18_LENGTH 11
#define TEXT_19_LENGTH 8
#else
#define TEXT_16_LENGTH 39
#define TEXT_17_LENGTH 4
#define TEXT_18_LENGTH 11
#define TEXT_19_LENGTH 35
#endif
#define TEXT_20_LENGTH 3
#define TEXT_21_LENGTH 2
#define TEXT_22_LENGTH 1
#define TEXT_23_LENGTH 1
#define TEXT_24_LENGTH 4
#if REGION > REGION_JAPAN
#define TEXT_25_LENGTH 2
#define TEXT_26_LENGTH 6
#define TEXT_27_LENGTH 6
#define TEXT_28_LENGTH 6
#define TEXT_29_LENGTH 4
#define TEXT_30_LENGTH 5
#define TEXT_31_LENGTH 2
#define TEXT_32_LENGTH 1
#define TEXT_33_LENGTH 36
#define TEXT_34_LENGTH 5
#define TEXT_35_LENGTH 42
#define TEXT_36_LENGTH 48
#define TEXT_37_LENGTH 31
#define TEXT_38_LENGTH 51
#define TEXT_39_LENGTH 54
#define TEXT_40_LENGTH 43
#define TEXT_41_LENGTH 20
#define TEXT_42_LENGTH 49
#define TEXT_43_LENGTH 10
#define TEXT_44_LENGTH 55
#define TEXT_45_LENGTH 28
#define TEXT_46_LENGTH 43
#define TEXT_47_LENGTH 35
#define TEXT_48_LENGTH 28
#define TEXT_49_LENGTH 6
#define TEXT_50_LENGTH 49
#define TEXT_51_LENGTH 39
#define TEXT_52_LENGTH 35
#define TEXT_53_LENGTH 49
#define TEXT_54_LENGTH 49
#define TEXT_55_LENGTH 53
#define TEXT_56_LENGTH 20
#define TEXT_57_LENGTH 40
#define TEXT_58_LENGTH 11
#define TEXT_59_LENGTH 44
#define TEXT_60_LENGTH 35
#define TEXT_61_LENGTH 41
#define TEXT_62_LENGTH 27
#define TEXT_63_LENGTH 36
#define TEXT_64_LENGTH 5
#define TEXT_65_LENGTH 41
#define TEXT_66_LENGTH 37
#define TEXT_67_LENGTH 34
#define TEXT_68_LENGTH 55
#define TEXT_69_LENGTH 49
#define TEXT_70_LENGTH 45
#define TEXT_71_LENGTH 20
#define TEXT_72_LENGTH 34
#define TEXT_73_LENGTH 11
#define TEXT_74_LENGTH 46
#define TEXT_75_LENGTH 21
#define TEXT_76_LENGTH 39
#define TEXT_77_LENGTH 38
#define TEXT_78_LENGTH 34
#define TEXT_79_LENGTH 5
#define TEXT_80_LENGTH 48
#define TEXT_81_LENGTH 44
#define TEXT_82_LENGTH 31
#define TEXT_83_LENGTH 57
#define TEXT_84_LENGTH 39
#define TEXT_85_LENGTH 50
#define TEXT_86_LENGTH 21
#define TEXT_87_LENGTH 54
#define TEXT_88_LENGTH 35
#define TEXT_89_LENGTH 32
#endif
#include "ev0045/script/text.inc"

extern NJS_ACTION tails_run_action;

/* @hack type: tikal_player_step by its address in TIKAL_PROG.PRS, not by
 * name. SHC then keeps event_wait's address in R13 and event_camera_set_pos's
 * in R12 (0x0cb8008a, 0x0cb80108). by name, the two trade, and 54 of 977
 * words differ */
#ifdef NONMATCHING
/* GCC's link lays TIKAL_PROG.PRS out anew, so tikal_player_step needn't lie
 * at 0x0cb00000 */
#define TIKAL_PLAYER_STEP tikal_player_step
#else
#define TIKAL_PLAYER_STEP ((void (*)(struct task *))0x0cb00000)
#endif

extern NJS_ACTION ev0045_tikal_action_0;
extern NJS_ACTION ev0045_tikal_action_1;
extern NJS_ACTION ev0045_tikal_action_2;

#if REGION <= REGION_JAPAN
void ev0045_script(int phase)
{
    switch (phase) {
    case EVENT_LOAD:
        break;
    case EVENT_PLAY:
        sound_load_file("e_000d.mlt");
        event_sound_init(1);
        event_camera_take();
        event_pads_off();
        event_take_control();
        event_reset_player(0);
        stream_request_music(MUSIC_TICAL);
        event_create_player(2, TIKAL_PLAYER_STEP, 17.69F, 0.01F, 480.85F, 0,
                            0x8872, 0);
        event_wait(1);
        event_reset_player(2);
        event_set_pos(event_get_player(2), 17.69F, -0.1F, 480.85F);
        event_set_ang(event_get_player(2), 0, 0x8872, 0);
        event_wait(1);
        event_set_pos(event_get_player(0), -51.4F, -0.02F, 528.23F);
        event_set_ang(event_get_player(0), 0, 0x263d, 0);
        event_wait(1);
        event_run_to_speed(event_get_player(0), -27.91F, 0.007F, 536.82F, 0.2F,
                           0.06F);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 0, -19.36F, 2.65F, 541.28F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0x0285, 0x2f11, 0);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 140, -19.98F, 2.04F, 549.88F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 140, 0x0500, 0x1511, 0);
        event_clear_motions(event_get_player(0));
        event_play_action(event_get_player(0), &tails_run_action,
                          &tails_texlist, 1.0F, EVENT_REPEAT, 0);
        event_voice_play(1256);
        event_message_wait(0, TEXT_1);
        event_wait(100);
        event_clear_motions(event_get_player(0));
        event_wait(10);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 25, -30.93F, 4.24F, 552.56F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 25, 0x0200, 0xe911, 0);
        event_clear_motions(event_get_player(0));
        event_set_ang(event_get_player(0), 0, 0x6ad7, 0);
        event_wait(70);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 0, 19.16F, 7.49F, 470.77F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0xfe00, 0x6e11, 0);
        event_play_action(event_get_player(2), &ev0045_tikal_action_1,
                          &tikal_texlist, 0.5F, 0, 8);
        event_wait(1);
        event_wait_motions(event_get_player(2));
        event_camera_set_pos(EVENT_EASE_SMOOTH, 0, 12.15F, 6.37F, 493.61F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0xfc00, 0xee11, 0);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 80, 13.0F, 6.17F, 491.81F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 80, 0xfc00, 0xee11, 0);
        event_set_ang(event_get_player(2), 0, 0xee12, 0);
        event_wait(1);
        event_clear_motions(event_get_player(2));
        event_play_action(event_get_player(2), &ev0045_tikal_action_0,
                          &tikal_texlist, 0.1F, 0, 8);
        event_talk_stop(event_get_player(2));
        event_talk_start(event_get_player(2), TEXT_16);
        event_voice_play(1257);
        event_message_wait(0, TEXT_2);
        event_wait(30);
        event_wait_motions(event_get_player(2));
        event_camera_set_pos(EVENT_EASE_SMOOTH, 0, -28.03F, 3.15F, 524.97F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0x0300, 0x8511, 0);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 80, -28.03F, 3.15F, 524.97F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 80, 0x0300, 0x8511, 0);
        event_talk_stop(event_get_player(0));
        event_talk_start(event_get_player(0), TEXT_17);
        event_voice_play(1258);
        event_message_wait(0, TEXT_3);
        event_wait(20);
        event_voice_play(1259);
        event_message_wait(0, TEXT_4);
        event_wait(20);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 0, -25.15F, 5.16F, 560.33F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0xfb00, 0xf911, 0);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 330, -45.09F, 4.19F, 543.34F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 330, 0xfb00, 0xd311, 0);
        event_voice_play(1260);
        event_message_wait(0, TEXT_5);
        event_wait(100);
        event_message_close();
        event_wait(30);
        event_voice_play(1261);
        event_message_wait(0, TEXT_6);
        event_wait(60);
        event_talk_stop(event_get_player(2));
        event_talk_start(event_get_player(2), TEXT_18);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 0, 16.29F, 0.84F, 493.4F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0x1000, 0x0011, 0);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 250, 16.28F, 2.75F, 488.78F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 250, 0x1000, 0x0011, 0);
        event_clear_motions(event_get_player(2));
        event_play_action(event_get_player(2), &ev0045_tikal_action_2,
                          &tikal_texlist, 0.1F, 0, 8);
        event_wait(50);
        event_voice_play(1262);
        event_message_wait(0, TEXT_7);
        event_wait(90);
        event_voice_play(1263);
        event_message_wait(0, TEXT_8);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 0, -28.36F, 6.0F, 529.11F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0x0100, 0x8011, 0);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 150, -28.36F, 5.94F, 527.11F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 150, 0x0100, 0x8011, 0);
        event_wait(150);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 0, 6.65F, 5.88F, 486.38F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0x0200, 0xcf11, 0);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 200, 7.58F, 5.93F, 486.02F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 200, 0x0200, 0xcf11, 0);
        event_talk_stop(event_get_player(2));
        event_talk_start(event_get_player(2), TEXT_19);
        event_clear_motions(event_get_player(2));
        event_play_action(event_get_player(2), &ev0045_tikal_action_3,
                          &tikal_texlist, 0.1F, 0, 8);
        event_voice_play(1264);
        event_message_wait(0, TEXT_9);
        event_wait(140);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 0, -118.87F, 72.92F, 494.91F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0xea00, 0xbc11, 0);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 200, -120.51F, 72.92F, 511.83F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 200, 0xea00, 0xbc11, 0);
        event_voice_play(1265);
        event_message_wait(0, TEXT_10);
        event_talk_stop(event_get_player(2));
        event_talk_start(event_get_player(2), TEXT_20);
        event_wait(150);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 0, 22.13F, 4.19F, 470.12F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0x0200, 0x7011, 0);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 100, 20.28F, 4.19F, 469.36F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 100, 0x0200, 0x7011, 0);
        event_voice_play(1266);
        event_message_wait(0, TEXT_11);
        event_talk_stop(event_get_player(2));
        event_talk_start(event_get_player(2), TEXT_21);
        event_wait(100);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 0, 16.79F, 6.77F, 488.61F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0xff00, 0x014a, 0);
        event_talk_stop(event_get_player(2));
        event_talk_start(event_get_player(2), TEXT_22);
        event_voice_play(1267);
        event_message_wait(0, TEXT_12);
        event_wait(80);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 0, -28.29F, 5.9F, 528.7F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0x0300, 0x8411, 0);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 40, -28.19F, 5.98F, 529.697F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 40, 0x0300, 0x8411, 0);
        event_talk_stop(event_get_player(0));
        event_talk_start(event_get_player(0), TEXT_23);
        event_voice_play(1268);
        event_message_wait(0, TEXT_13);
        event_wait(40);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 0, -27.46F, 5.98F, 553.15F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0x0200, 0xf611, 0);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 150, -21.56F, 5.98F, 554.16F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 150, 0x0200, 0xfe11, 0);
        event_voice_play(1269);
        event_message_wait(0, TEXT_14);
        event_wait(40);
        event_voice_play(1270);
        event_message_wait(0, TEXT_15);
        event_wait(30);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 0, 13.88F, 5.58F, 487.6F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0x0400, 0xee11, 0);
        event_talk_stop(event_get_player(2));
        event_talk_start(event_get_player(2), TEXT_24);
        event_clear_motions(event_get_player(2));
        event_play_action(event_get_player(2), &ev0045_tikal_action_0,
                          &tikal_texlist, 0.07F, 0, 32);
        event_wait(60);
        event_message_close();
        event_white_start_hold(60, 30, 0);
        event_sound_start(0, SE_TIKAL_CHIME, 1800);
        event_sound_fade_volume(0, -120, 120);
        event_wait(90);
        break;
    case EVENT_END:
        event_sound_stop_all();
        event_reset_player(0);
        /* the event_sound_stop_all two lines up freed the slots, so this one
         * does nothing */
        event_sound_stop_all();
        event_kill_player(2);
        event_white_kill();
        event_camera_release();
        event_pads_on();
        break;
    case EVENT_UNLOAD:
        break;
    }
}
#else
/* the event's messages in each language of text_language */
static const char *ev0045_japanese_messages[15] = {
    TEXT_1, TEXT_2,  TEXT_3,  TEXT_4,  TEXT_5,  TEXT_6,  TEXT_7, TEXT_8,
    TEXT_9, TEXT_10, TEXT_11, TEXT_12, TEXT_13, TEXT_14, TEXT_15};
static const char *ev0045_english_messages[15] = {
    TEXT_16, TEXT_19, TEXT_33, TEXT_34, TEXT_35, TEXT_36, TEXT_37, TEXT_38,
    TEXT_39, TEXT_40, TEXT_41, TEXT_42, TEXT_43, TEXT_44, TEXT_45};
static const char *ev0045_french_messages[15] = {
    TEXT_46, TEXT_47, TEXT_48, TEXT_49, TEXT_50, TEXT_51, TEXT_52, TEXT_53,
    TEXT_54, TEXT_55, TEXT_56, TEXT_57, TEXT_58, TEXT_59, TEXT_60};
static const char *ev0045_spanish_messages[15] = {
    TEXT_61, TEXT_62, TEXT_63, TEXT_64, TEXT_65, TEXT_66, TEXT_67, TEXT_68,
    TEXT_69, TEXT_70, TEXT_71, TEXT_72, TEXT_73, TEXT_74, TEXT_75};
static const char *ev0045_german_messages[15] = {
    TEXT_76, TEXT_77, TEXT_78, TEXT_79, TEXT_80, TEXT_81, TEXT_82, TEXT_83,
    TEXT_84, TEXT_85, TEXT_86, TEXT_87, TEXT_43, TEXT_88, TEXT_89};
static const char **ev0045_messages[TEXT_LANGUAGES] = {
    ev0045_japanese_messages, ev0045_english_messages, ev0045_french_messages,
    ev0045_spanish_messages, ev0045_german_messages};

void ev0045_script(int phase)
{
    /* @hack redundant: four reads, each dropped. SHC 5.1 then deals the
     * callee-saved registers as US's build does. without the first, 123 of
     * 1716 words differ; without the second, 8; the third, 8; the fourth,
     * 14 */
    (void)text_language;
    (void)event_reset_player;
    (void)event_camera_set_ang;
    (void)event_set_pos;
    switch (phase) {
    case EVENT_LOAD:
        break;
    case EVENT_PLAY:
        sound_load_file("e_000d.mlt");
        event_sound_init(1);
        event_camera_take();
        event_pads_off();
        event_take_control();
        event_reset_player(0);
        stream_request_music(MUSIC_TICAL);
        event_create_player(2, TIKAL_PLAYER_STEP, 17.69F, 0.01F, 480.85F, 0,
                            0x8872, 0);
        event_wait(1);
        event_reset_player(2);
        event_set_pos(event_get_player(2), 17.69F, -0.1F, 480.85F);
        event_set_ang(event_get_player(2), 0, 0x8872, 0);
        event_wait(1);
        event_set_pos(event_get_player(0), -51.4F, -0.02F, 528.23F);
        event_set_ang(event_get_player(0), 0, 0x263d, 0);
        event_wait(1);
        event_run_to_speed(event_get_player(0), -27.91F, 0.007F, 536.82F, 0.2F,
                           0.06F);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 0, -19.36F, 2.65F, 541.28F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0x0285, 0x2f11, 0);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 140, -19.98F, 2.04F, 549.88F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 140, 0x0500, 0x1511, 0);
        event_clear_motions(event_get_player(0));
        event_play_action(event_get_player(0), &tails_run_action,
                          &tails_texlist, 1.0F, EVENT_REPEAT, 0);
        event_voice_play(732);
        event_message_wait(0, ev0045_messages[text_language][0]);
        event_wait(100);
        event_clear_motions(event_get_player(0));
        event_wait(10);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 25, -30.93F, 4.24F, 552.56F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 25, 0x0200, 0xe911, 0);
        event_clear_motions(event_get_player(0));
        event_set_ang(event_get_player(0), 0, 0x6ad7, 0);
        event_wait(70);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 0, 19.16F, 7.49F, 470.77F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0xfe00, 0x6e11, 0);
        event_play_action(event_get_player(2), &ev0045_tikal_action_1,
                          &tikal_texlist, 0.5F, 0, 8);
        event_wait(1);
        event_wait_motions(event_get_player(2));
        event_talk_stop(event_get_player(2));
        event_camera_set_pos(EVENT_EASE_SMOOTH, 0, 12.15F, 6.37F, 493.61F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0xfc00, 0xee11, 0);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 80, 13.0F, 6.17F, 491.81F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 80, 0xfc00, 0xee11, 0);
        if (voice_language == VOICE_ENGLISH) {
            event_talk_start(event_get_player(2), TEXT_25);
        }
        event_set_ang(event_get_player(2), 0, 0xee12, 0);
        event_wait(1);
        event_clear_motions(event_get_player(2));
        event_play_action(event_get_player(2), &ev0045_tikal_action_0,
                          &tikal_texlist, 0.1F, 0, 8);
        if (voice_language == VOICE_JAPANESE) {
            event_talk_start(event_get_player(2), TEXT_26);
        }
        event_voice_play(733);
        event_message_wait(0, ev0045_messages[text_language][1]);
        event_wait(30);
        event_wait_motions(event_get_player(2));
        event_camera_set_pos(EVENT_EASE_SMOOTH, 0, -28.03F, 3.15F, 524.97F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0x0300, 0x8511, 0);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 80, -28.03F, 3.15F, 524.97F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 80, 0x0300, 0x8511, 0);
        if (voice_language == VOICE_JAPANESE) {
            event_talk_stop(event_get_player(0));
        }
        event_talk_start(event_get_player(0), TEXT_17);
        event_voice_play(734);
        event_message_wait(0, ev0045_messages[text_language][2]);
        event_wait(20);
        event_voice_play(735);
        event_message_wait(0, ev0045_messages[text_language][3]);
        event_wait(20);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 0, -25.15F, 5.16F, 560.33F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0xfb00, 0xf911, 0);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 330, -45.09F, 4.19F, 543.34F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 330, 0xfb00, 0xd311, 0);
        event_voice_play(736);
        event_message_wait(0, ev0045_messages[text_language][4]);
        event_wait(100);
        event_message_close();
        event_wait(20);
        event_voice_play(737);
        event_message_wait(0, ev0045_messages[text_language][5]);
        event_wait(60);
        event_talk_stop(event_get_player(2));
        if (voice_language == VOICE_JAPANESE) {
            event_talk_start(event_get_player(2), TEXT_18);
        }
        event_camera_set_pos(EVENT_EASE_SMOOTH, 0, 16.29F, 0.84F, 493.4F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0x1000, 0x0011, 0);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 250, 16.28F, 2.75F, 488.78F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 250, 0x1000, 0x0011, 0);
        event_clear_motions(event_get_player(2));
        event_play_action(event_get_player(2), &ev0045_tikal_action_2,
                          &tikal_texlist, 0.1F, 0, 8);
        event_wait(50);
        event_voice_play(738);
        event_message_wait(0, ev0045_messages[text_language][6]);
        if (voice_language == VOICE_ENGLISH) {
            event_talk_start(event_get_player(2), TEXT_27);
        }
        event_wait(70);
        if (voice_language == VOICE_ENGLISH) {
            event_talk_stop(event_get_player(2));
        }
        event_wait(20);
        event_voice_play(739);
        event_message_wait(0, ev0045_messages[text_language][7]);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 0, -28.36F, 6.0F, 529.11F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0x0100, 0x8011, 0);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 150, -28.36F, 5.94F, 527.11F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 150, 0x0100, 0x8011, 0);
        event_wait(150);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 0, 6.65F, 5.88F, 486.38F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0x0200, 0xcf11, 0);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 200, 7.58F, 5.93F, 486.02F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 200, 0x0200, 0xcf11, 0);
        if (voice_language != VOICE_JAPANESE) {
        } else {
            /* @hack redundant: an empty block that never runs. without it, 4
             * of 1716 words differ */
            if (0) {
            }
            event_talk_stop(event_get_player(2));
            if (voice_language == VOICE_JAPANESE) {
                event_talk_start(event_get_player(2), TEXT_28);
            }
        }
        if (voice_language == VOICE_ENGLISH) {
            event_talk_start(event_get_player(2), TEXT_29);
        }
        event_clear_motions(event_get_player(2));
        event_play_action(event_get_player(2), &ev0045_tikal_action_3,
                          &tikal_texlist, 0.1F, 0, 8);
        event_voice_play(740);
        event_message_wait(0, ev0045_messages[text_language][8]);
        event_wait(140);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 0, -118.87F, 72.92F, 494.91F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0xea00, 0xbc11, 0);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 200, -120.51F, 72.92F, 511.83F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 200, 0xea00, 0xbc11, 0);
        event_voice_play(741);
        event_message_wait(0, ev0045_messages[text_language][9]);
        if (voice_language == VOICE_JAPANESE) {
            event_talk_stop(event_get_player(2));
        }
        if (voice_language == VOICE_ENGLISH) {
            event_talk_stop(event_get_player(2));
        }
        if (voice_language == VOICE_JAPANESE) {
            event_talk_start(event_get_player(2), TEXT_20);
        }
        if (voice_language == VOICE_ENGLISH) {
            event_talk_start(event_get_player(2), TEXT_30);
        }
        event_wait(150);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 0, 22.13F, 4.19F, 470.12F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0x0200, 0x7011, 0);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 100, 20.28F, 4.19F, 469.36F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 100, 0x0200, 0x7011, 0);
        event_voice_play(742);
        event_message_wait(0, ev0045_messages[text_language][10]);
        if (voice_language == VOICE_JAPANESE) {
            event_talk_stop(event_get_player(2));
        }
        if (voice_language == VOICE_ENGLISH) {
            event_talk_stop(event_get_player(2));
        }
        event_talk_start(event_get_player(2), TEXT_21);
        event_wait(100);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 0, 16.79F, 6.77F, 488.61F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0xff00, 0x014a, 0);
        event_talk_stop(event_get_player(2));
        if (voice_language == VOICE_JAPANESE) {
            event_talk_start(event_get_player(2), TEXT_22);
        }
        if (voice_language == VOICE_ENGLISH) {
            event_talk_start(event_get_player(2), TEXT_31);
        }
        event_voice_play(743);
        event_message_wait(0, ev0045_messages[text_language][11]);
        event_wait(80);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 0, -28.29F, 5.9F, 528.7F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0x0300, 0x8411, 0);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 40, -28.19F, 5.98F, 529.697F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 40, 0x0300, 0x8411, 0);
        if (voice_language == VOICE_JAPANESE) {
            event_talk_stop(event_get_player(0));
        }
        if (voice_language == VOICE_ENGLISH) {
            event_talk_stop(event_get_player(0));
        }
        event_talk_start(event_get_player(0), TEXT_23);
        event_voice_play(744);
        event_message_wait(0, ev0045_messages[text_language][12]);
        event_wait(40);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 0, -27.46F, 5.98F, 553.15F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0x0200, 0xf611, 0);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 150, -21.56F, 5.98F, 554.16F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 150, 0x0200, 0xfe11, 0);
        event_voice_play(745);
        event_message_wait(0, ev0045_messages[text_language][13]);
        event_wait(40);
        event_voice_play(746);
        event_message_wait(0, ev0045_messages[text_language][14]);
        event_wait(30);
        event_camera_set_pos(EVENT_EASE_SMOOTH, 0, 13.88F, 5.58F, 487.6F);
        event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 0x0400, 0xee11, 0);
        event_talk_stop(event_get_player(2));
        if (voice_language == VOICE_JAPANESE) {
            event_talk_start(event_get_player(2), TEXT_24);
        }
        if (voice_language == VOICE_ENGLISH) {
            event_talk_start(event_get_player(2), TEXT_32);
        }
        event_clear_motions(event_get_player(2));
        event_play_action(event_get_player(2), &ev0045_tikal_action_0,
                          &tikal_texlist, 0.07F, 0, 32);
        event_wait(35);
        if (voice_language == VOICE_ENGLISH) {
            event_talk_stop(event_get_player(2));
        }
        event_wait(25);
        event_message_close();
        event_white_start_hold(60, 30, 0);
        event_sound_start(0, SE_TIKAL_CHIME, 1800);
        event_sound_fade_volume(0, -120, 120);
        event_wait(90);
        break;
    case EVENT_END:
        event_sound_stop_all();
        event_reset_player(0);
        /* the event_sound_stop_all two lines up freed the slots, so this one
         * does nothing */
        event_sound_stop_all();
        event_kill_player(2);
        event_white_kill();
        event_camera_release();
        event_pads_on();
        break;
    case EVENT_UNLOAD:
        break;
    }
}
#endif

struct texture_pvm ev0045_textures[] = {
    {"TIKAL", &tikal_texlist},
    {NULL, NULL},
};
