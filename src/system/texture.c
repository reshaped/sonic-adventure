/* loading and releasing the texture lists of the characters, the regular
 * sets, the stages and their acts */
#include <ninja.h>
#include <sg_xpt.h>
#include <shinobi.h>
#include <stdio.h>
#if REGION > REGION_JAPAN
#include <string.h>
#endif

#include "adv00/land0_textures.h"
#include "adv00/land1_textures.h"
#include "adv00/land2_textures.h"
#include "adv00/land3_textures.h"
#include "adv00/land4_textures.h"
#include "adv00/land5_textures.h"
#include "adv00/texlists.h"
#include "adv0100/texlists.h"
#include "adv0130/egg_carrier_inside.h"
#include "adv02/texlists.h"
#include "adv03/act0_textures.h"
#include "adv03/act1_textures.h"
#include "adv03/act2_textures.h"
#include "adv03/past.h"
#include "adv03/pvms.h"
#include "al_garden00/textures.h"
#include "al_garden02/texlists.h"
#include "al_main/icon.h"
#include "al_main/models.h"
#include "al_race/pvms.h"
#include "animal/barrier.h"
#include "animal/textures.h"
#include "b_chaos0/pvms.h"
#include "b_chaos2/pvms.h"
#include "b_chaos4/pvms.h"
#include "b_chaos6/pvms.h"
#include "b_chaos7/act_textures.h"
#include "b_chaos7/pvms.h"
#include "b_e101/pvms.h"
#include "b_e101_r/pvms.h"
#include "b_egm1/pvms.h"
#include "b_egm2/pvms.h"
#include "b_egm3/pvms.h"
#include "b_robo/pvms.h"
#include "chao/chao.h"
#include "enemy/leon.h"
#include "enemy/robo.h"
#include "enemy/saru.h"
#include "enemy/snake.h"
#include "enemy/spina.h"
#include "enemy/uni.h"
#include "hud/boss_name.h"
#include "hud/life_gauge.h"
#include "minicart/pvms.h"
#include "object/piece.h"
#include "object/tikal_light.h"
#include "player/big_kaeru_textures.h"
#include "player/big_models.h"
#include "player/e102_bonus.h"
#include "player/e102_hit.h"
#include "player/effects.h"
#include "player/player.h"
#include "player/race.h"
#include "player/textures.h"
#include "progress/emblem.h"
#include "progress/progress.h"
#include "sboard/pvms.h"
#include "shooting/act1_textures.h"
#include "shooting/act2_textures.h"
#include "shooting/gauge.h"
#include "shooting/hud.h"
#include "shooting/reticle.h"
#include "shooting/texlists.h"
#include "stage/stage.h"
#include "stg00/texlists.h"
#include "stg01/land0_textures.h"
#include "stg01/land1_textures.h"
#include "stg01/land2_textures.h"
#include "stg01/pvms.h"
#include "stg02/land0_textures.h"
#include "stg02/land1_textures.h"
#include "stg02/land2_textures.h"
#include "stg02/pvms.h"
#include "stg03/pvms.h"
#include "stg04/land0_textures.h"
#include "stg04/land1_textures.h"
#include "stg04/land2_textures.h"
#include "stg04/police.h"
#include "stg04/texlists.h"
#include "stg05/e104_textures.h"
#include "stg05/explosion_textures.h"
#include "stg05/land0_textures.h"
#include "stg05/land1_textures.h"
#include "stg05/land2_textures.h"
#include "stg05/rock_burst.h"
#include "stg05/texlists.h"
#include "stg06/aclift.h"
#include "stg06/models.h"
#include "stg06/shots.h"
#include "stg06/skydeck01_textures.h"
#include "stg06/skydeck02_textures.h"
#include "stg06/skydeck03_textures.h"
#include "stg07/obj_ruin_textures.h"
#include "stg07/ruin01_textures.h"
#include "stg07/ruin02_textures.h"
#include "stg07/ruin03_textures.h"
#include "stg08/icecap01_textures.h"
#include "stg08/icecap02_textures.h"
#include "stg08/icecap03_textures.h"
#include "stg08/pvms.h"
#include "stg09/casino01_textures.h"
#include "stg09/casino02_textures.h"
#include "stg09/casino03_textures.h"
#include "stg09/casino04_textures.h"
#include "stg09/pvms.h"
#include "stg10/gacha_robot_textures.h"
#include "stg10/obj_finalegg_textures.h"
#include "stg10/pom.h"
#include "stg12/pvms.h"
#include "system/loader.h"
#if REGION > REGION_JAPAN
#include "system/language.h"
#endif
#include "system/prs.h"
#include "system/texlists.h"
#include "system/texture.h"
#include "tikal_prog/tikal.h"

/* texlist_slots' slots: the regular slot, then from SLOT_STAGE the stage's
 * four */
#define SLOT_REGULAR 0
#define SLOT_STAGE 1
#define TEXLIST_SLOTS 5

/* the most textures texture_load_pvm can take from one PVM: the length of
 * its scratch list */
#define PVM_TEXTURES 512

/* the room in regular_texlists and in stage_texlists, the null included */
#define REGULAR_TEXLISTS 32
#define STAGE_TEXLISTS 65

/* the tries load_prs and texture_load_prs_file make at an open, and at a
 * read. between two opens, they wait out OPEN_WAIT passes of an empty
 * loop */
#define TRIES 3
#define OPEN_WAIT 1000

#if REGION <= REGION_JAPAN
/* the room a file is read into below the end of its area: its size,
 * rounded up to a multiple of 256 */
/* @bug memory: the read's last sector writes up to 1792 bytes past the
 * room, which is the file's size rounded up to a multiple of 256 where the
 * read writes whole sectors. load_prs's room ends at WORK_AREA_END, where
 * the heap starts, and syMallocInit puts its first block's header 32 bytes
 * in: OBJ_REGULAR.PRS's read, of 155785 bytes, runs the whole 1792. the
 * rounding is the AND R0,R1 at 0x8c09f0a0, and at 0x8c09f180 in
 * texture_load_prs_file, whose room ends at WORK_AREA */
#ifdef NONMATCHING
/* repairs the room the tag names: it holds the file's whole sectors, so the
 * read ends at its area's end */
#define FILE_ROOM(size) (SECTORS(size) * SECTOR_SIZE)
#else
#define FILE_ROOM(size) (((size) + 255) & ~255)
#endif
#else
/* the most textures of one list load_texlist renames */
#define TEXTURE_RENAMES 64

/* the files of the regular set's CON_REGULAR in languages but Japanese, and
 * the texture files texture_renames names */
#define TEXT_1_LENGTH 13
#define TEXT_2_LENGTH 13
#define TEXT_3_LENGTH 13
#define TEXT_4_LENGTH 13
#define TEXT_5_LENGTH 13
#define TEXT_6_LENGTH 13
#define TEXT_7_LENGTH 12
#define TEXT_8_LENGTH 14
#include "system/texture/text.inc"
#define CON_REGULAR_LATIN TEXT_1
#define OBJ_AL_RACE_LATIN TEXT_2
#define CHAO_HYOUJI_ENGLISH TEXT_3
#define CHAO_HYOUJI_FRENCH TEXT_4
#define CHAO_HYOUJI_SPANISH TEXT_5
#define CHAO_HYOUJI_GERMAN TEXT_6
#define RENAMED_TEXTURE TEXT_7
#define RENAMED_TEXTURE_FILE TEXT_8

/* the room a file is read into below the end of its area: its whole
 * sectors, so the read ends at the area's end (Japan's room, the size
 * rounded up to 256, let the last sector's read write past it) */
#define FILE_ROOM(size) (SECTORS(size) * SECTOR_SIZE)
#endif

static Sint32 load_prs(char *name, NJS_TEXLIST *texlist);

/* the lists texture_release_regular releases, up to a null. they are
 * meant to be the regular set's lists after its first. texture_load_regular
 * stores them all in the first entry, and then a null over them */
static NJS_TEXLIST *regular_texlists[REGULAR_TEXLISTS];
/* a regular set's first list, then the current stage's first four, or null
 * for an empty slot */
static NJS_TEXLIST *texlist_slots[TEXLIST_SLOTS];
/* the stage's lists after its first four, ending at a null */
static NJS_TEXLIST *stage_texlists[STAGE_TEXLISTS];
/* the scratch list texture_load_pvm loads each PVM into. past the last
 * PVM's textures, it holds what earlier loads left */
static NJS_TEXNAME pvm_textures[PVM_TEXTURES];

/* the shelter keeps its acts' pvms in its module */
static struct act_textures shelter_acts[] = {
    {STAGE_ACT(STAGE_SHELTER, 0), 10, 0, shelter_act0_pvms},
    {STAGE_ACT(STAGE_SHELTER, 1), 2, 0, shelter_act1_pvms},
    {STAGE_ACT(STAGE_SHELTER, 2), 4, 0, shelter_act2_pvms},
    {STAGE_ACT(STAGE_SHELTER, 3), 1, 0, shelter_act3_pvms},
};

/* each stage's list of pvms, from here to stage_pvms. the first four
 * entries take the stage's slots, and a null texlist leaves its slot empty.
 * the entries after the fourth end at a null texlist */
static struct texture_pvm shooting1_pvms[] = {
    {"SHOOTING0", &shooting0_texlist},
    {NULL, NULL},
    {NULL, NULL},
    {NULL, NULL},
    {NULL, &lock_texlist},
    {NULL, &gauge_texlist},
    {NULL, &score_texlist},
    {"SHOOTING1", &shooting1_texlist},
    {NULL, NULL},
};

static struct texture_pvm shooting2_pvms[] = {
    {"SHOOTING0", &shooting0_texlist},
    {NULL, NULL},
    {NULL, NULL},
    {NULL, NULL},
    {NULL, &lock_texlist},
    {NULL, &gauge_texlist},
    {NULL, &score_texlist},
    {"SHOOTING2", &shooting2_texlist},
    {"CHAOS_LIFEGAUGE", &chaos_lifegauge_texlist},
    {NULL, &b32ascii_texlist},
    {NULL, NULL},
};

static struct texture_pvm highway_pvms[] = {
    {"OBJ_HIGHWAY", &obj_highway_texlist},
    {"NISEPAT", &police_texlist},
    {"SUPI_SUPI", &supi_supi_texlist},
    {"UNI_A_UNIBODY", &uni_a_unibody_texlist},
    {"TOGEBALL_TOGEBALL", &togeball_togeball_texlist},
    {"OBJ_HIGHWAY2", &obj_highway2_texlist},
    {"USA", &usa_texlist},
    {"BANB", &banb_texlist},
    {"WARA", &wara_texlist},
    {"TUBA", &tuba_texlist},
    {"KOAR", &koar_texlist},
    {"MILESRACE", &milesrace_texlist},
    {NULL, NULL},
};

static struct texture_pvm mountain_pvms[] = {
    {"OBJ_MOUNTAIN", &obj_mountain_texlist},
    {"E_SARU", &e_saru_texlist},
    {"SUPI_SUPI", &supi_supi_texlist},
    {"UNI_C_UNIBODY", &uni_c_unibody_texlist},
    {"E_BOMB", &e_bomb_texlist},
    {"TOGEBALL_TOGEBALL", &togeball_togeball_texlist},
    {"MOUNTAIN_STEAM", &rock_burst_dust_texlist},
    {"MOUNTAIN_E104", &mountain_e104_texlist},
    {"MOUNTAIN_MEXPLOSION", &mexplosion_texlist},
    {"YOUGAN_ANIM", &lava_anim_texlist},
    {"ZOU", &zou_texlist},
    {"GORI", &gori_texlist},
    {"LION", &lion_texlist},
    {"OUM", &oum_texlist},
    {"MOGU", &mogu_texlist},
    {"CHAOS_LIFEGAUGE", &chaos_lifegauge_texlist},
    {NULL, &b32ascii_texlist},
    {"MOUNTAIN_CARRIER", &dat_0caaeea0},
    {"TUBA", &tuba_texlist},
    {NULL, NULL},
};

static struct texture_pvm sky_deck_pvms[] = {
    {"OBJ_SKYDECK", &obj_skydeck_texlist},
    {"E_AIRCRAFT", &aclift_texlist},
    {"SUPI_SUPI", &supi_supi_texlist},
    {"UNI_A_UNIBODY", &uni_a_unibody_texlist},
    {"TOGEBALL_TOGEBALL", &togeball_togeball_texlist},
    {"AIR_SIGNAL", &aclift_lamp_texlist},
    {"TUBA", &tuba_texlist},
    {"OUM", &oum_texlist},
    {"KUJA", &kuja_texlist},
    {"LION", &lion_texlist},
    {"SUKA", &suka_texlist},
    {"MILESRACE", &milesrace_texlist},
    {NULL, &shots_texlist},
    {NULL, NULL},
};

static struct texture_pvm ruin_pvms[] = {
    {"OBJ_RUIN", &obj_ruin_texlist},
    {"OBJ_RUIN2", &obj_ruin2_texlist},
    {"E_LEON", &e_leon_texlist},
    {"E_SNAKE", &e_snake_texlist},
    {"UNI_C_UNIBODY", &uni_c_unibody_texlist},
    {"GORI", &gori_texlist},
    {"LION", &lion_texlist},
    {"ZOU", &zou_texlist},
    {"PEN", &pen_texlist},
    {"MOGU", &mogu_texlist},
    {NULL, NULL},
};

static struct texture_pvm final_pvms[] = {
    {"OBJ_FINALEGG", &obj_finalegg_texlist},
    {"E_ROBO", &e_robo_texlist},
    {"SUPI_SUPI", &supi_supi_texlist},
    {NULL, NULL},
    {"EFF_FINALEGG_POM", &final_pom_texlist},
    {"GACHAPON", &gacha_robot_texlist},
    {"USA", &usa_texlist},
    {"BANB", &banb_texlist},
    {"WARA", &wara_texlist},
    {"GORI", &gori_texlist},
    {"MOGU", &mogu_texlist},
    {NULL, NULL},
};

static struct texture_pvm station_square_pvms[] = {
    {"OBJ_SS", &obj_ss_texlist},
    {NULL, NULL},
    {NULL, NULL},
    {NULL, NULL},
    {"SSCAR", &sscar_texlist},
    {"SS_DENTOU", &ss_dentou_texlist},
    {"SS_KANBAN", &ss_kanban_texlist},
    {"SS_PEOPLE", &ss_people_texlist},
    {"SS_EKIIN", &dat_0cb2c994},
    {"SS_MIZUGI", &dat_0cb2c9f0},
    {"SS_BURGER", &dat_0cb2cac4},
    {"SS_BG", &ss_bg_texlist},
    {"EMBLEM", &emblem_texlist},
    {NULL, NULL},
};

static struct texture_pvm alife_ss_pvms[] = {
    {NULL, NULL},
    {NULL, NULL},
    {NULL, NULL},
    {NULL, NULL},
    {"CHAO", &alife_chao_texlist},
    {"AL_ICON", &alife_icon_texlist},
    {"CHAO_OBJECT", &alife_objects_texlist},
    {"CHAO_HYOUJI", &alife_window_texlist},
    {"GARDEN00_OBJECT", &garden_objects_texlist},
    {"GOMA", &goma_texlist},
    {"USA", &usa_texlist},
    {"BANB", &banb_texlist},
    {"KOAR", &koar_texlist},
    {"OUM", &oum_texlist},
    {"KUJA", &kuja_texlist},
    {"PEN", &pen_texlist},
    {"TUBA", &tuba_texlist},
    {"WARA", &wara_texlist},
    {"ZOU", &zou_texlist},
    {"GORI", &gori_texlist},
    {"LION", &lion_texlist},
    {"MOGU", &mogu_texlist},
    {"RAKO", &rako_texlist},
    {"SUKA", &suka_texlist},
    {NULL, NULL},
};

static struct texture_pvm alife_eg_pvms[] = {
    {NULL, NULL},
    {NULL, NULL},
    {NULL, NULL},
    {NULL, NULL},
    {"CHAO", &alife_chao_texlist},
    {"AL_ICON", &alife_icon_texlist},
    {"CHAO_OBJECT", &alife_objects_texlist},
    {"CHAO_HYOUJI", &alife_window_texlist},
    {"GOMA", &goma_texlist},
    {"USA", &usa_texlist},
    {"BANB", &banb_texlist},
    {"KOAR", &koar_texlist},
    {"OUM", &oum_texlist},
    {"KUJA", &kuja_texlist},
    {"PEN", &pen_texlist},
    {"TUBA", &tuba_texlist},
    {"WARA", &wara_texlist},
    {"ZOU", &zou_texlist},
    {"GORI", &gori_texlist},
    {"LION", &lion_texlist},
    {"MOGU", &mogu_texlist},
    {"RAKO", &rako_texlist},
    {"SUKA", &suka_texlist},
    {NULL, NULL},
};

static struct texture_pvm alife_mr_pvms[] = {
    {NULL, NULL},
    {NULL, NULL},
    {NULL, NULL},
    {NULL, NULL},
    {"CHAO", &alife_chao_texlist},
    {"AL_ICON", &alife_icon_texlist},
    {"CHAO_OBJECT", &alife_objects_texlist},
    {"CHAO_HYOUJI", &alife_window_texlist},
    {"GARDEN02_OBJECT", &mine_cart_texlist},
    {"GOMA", &goma_texlist},
    {"USA", &usa_texlist},
    {"BANB", &banb_texlist},
    {"KOAR", &koar_texlist},
    {"OUM", &oum_texlist},
    {"KUJA", &kuja_texlist},
    {"PEN", &pen_texlist},
    {"TUBA", &tuba_texlist},
    {"WARA", &wara_texlist},
    {"ZOU", &zou_texlist},
    {"GORI", &gori_texlist},
    {"LION", &lion_texlist},
    {"MOGU", &mogu_texlist},
    {"RAKO", &rako_texlist},
    {"SUKA", &suka_texlist},
    {NULL, NULL},
};

/* a garden's Chao and animals, without its objects. nothing reads this
 * list */
static struct texture_pvm alife_pvms[] = {
    {NULL, NULL},
    {NULL, NULL},
    {NULL, NULL},
    {NULL, NULL},
    {"CHAO", &alife_chao_texlist},
    {"AL_ICON", &alife_icon_texlist},
    {"GOMA", &goma_texlist},
    {"USA", &usa_texlist},
    {"BANB", &banb_texlist},
    {"KOAR", &koar_texlist},
    {"OUM", &oum_texlist},
    {"KUJA", &kuja_texlist},
    {"PEN", &pen_texlist},
    {"TUBA", &tuba_texlist},
    {"WARA", &wara_texlist},
    {"ZOU", &zou_texlist},
    {"GORI", &gori_texlist},
    {"LION", &lion_texlist},
    {"MOGU", &mogu_texlist},
    {"RAKO", &rako_texlist},
    {"SUKA", &suka_texlist},
    {NULL, NULL},
};

/* most stages keep their pvm lists in their modules */
static struct texture_pvm *stage_pvms[STAGE_COUNT] = {
    practice_pvms, /* 0 practice */
    beach_pvms, /* 1 beach */
    windy_pvms, /* 2 windy */
    twinkle_pvms, /* 3 twinkle */
    highway_pvms, /* 4 highway */
    mountain_pvms, /* 5 mountain */
    sky_deck_pvms, /* 6 sky deck */
    ruin_pvms, /* 7 ruin */
    icecap_pvms, /* 8 icecap */
    casino_pvms, /* 9 casino */
    final_pvms, /* 10 final */
    NULL, /* 11 */
    shelter_pvms, /* 12 shelter */
    NULL, /* 13 */
    NULL, /* 14 */
    chaos0_pvms, /* 15 Chaos 0 */
    chaos2_pvms, /* 16 Chaos 2 */
    chaos4_pvms, /* 17 Chaos 4 */
    chaos6_pvms, /* 18 Chaos 6 */
    chaos7_pvms, /* 19 Chaos 7 */
    eggmobile1_pvms, /* 20 eggmobile1 */
    egm2_pvms, /* 21 eggmobile2 */
    eggmobile3_pvms, /* 22 eggmobile3 */
    eggmanrobo_pvms, /* 23 eggmanrobo */
    e101_pvms, /* 24 e101 */
    e101_r_pvms, /* 25 e101 r */
    station_square_pvms, /* 26 station square */
    station_square_pvms, /* 27 station square 2 */
    station_square_pvms, /* 28 station square 3 */
    egg_carrier_pvms, /* 29 egg carrier, in ADV0100 */
    NULL, /* 30 egg carrier 2 */
    NULL, /* 31 egg carrier 3 */
    egg_carrier_inside_pvms, /* 32 egg carrier inside, in ADV0130 */
    mystic_ruins_pvms, /* 33 mystic ruins */
    past_pvms, /* 34 past */
    cart_pvms, /* 35 cart */
    shooting1_pvms, /* 36 shooting1 */
    shooting2_pvms, /* 37 shooting2 */
    sunaboard_pvms, /* 38 sunaboard */
    alife_ss_pvms, /* 39 alife ss */
    alife_eg_pvms, /* 40 alife eg */
    alife_mr_pvms, /* 41 alife mr */
    race_pvms, /* 42 alife race */
};

/* the regular sets texture_load_regular loads, by regular_sets: the
 * regular pvms, and the shooting stages' two */
static struct texture_pvm regular_pvms[] = {
    {"OBJ_REGULAR", &obj_regular_texlist},
    {"EFF_REGULAR", &eff_regular_texlist},
    {"CON_REGULAR", &con_regular_texlist},
    {"EXTRA", &extra_texlist},
    {"HINT", &hint_texlist},
    {"EME_KIRAN", &eme_kiran_texlist},
    {NULL, &al_barria_texlist},
    {NULL, NULL},
};

static struct texture_pvm shooting_regular_pvms[] = {
    {"EFF_REGULAR", &eff_regular_texlist},
    {"CON_REGULAR", &con_regular_texlist},
    {NULL, NULL},
};

static struct texture_pvm *regular_sets[] = {
    regular_pvms,
    regular_pvms,
    shooting_regular_pvms,
};

Sint8 character_users[CHARACTER_COUNT] = {0};

static struct texture_pvm sonic_pvms[] = {
    {"SONIC", &sonic_texlist},
    {"SON_EFF", &son_eff_texlist},
    {NULL, NULL},
};

static struct texture_pvm tails_pvms[] = {
    {"MILES", &tails_texlist},
    {NULL, NULL},
};

static struct texture_pvm eggman_pvms[] = {
    {"EGGMAN", &eggman_texlist},
    {NULL, NULL},
};

static struct texture_pvm knuckles_pvms[] = {
    {"KNUCKLES", &knuckles_texlist},
    {"KNU_EFF", &knu_eff_texlist},
    {NULL, NULL},
};

static struct texture_pvm amy_pvms[] = {
    {"AMY", &amy_texlist},
    {"AMY_EFF", &amy_eff_texlist},
    {NULL, NULL},
};

static struct texture_pvm big_pvms[] = {
    {"BIG", &big_texlist},
    {"FISHING", &fishing_texlist},
    {"BIG_KAERU", &big_kaeru_texlist},
    {NULL, NULL},
};

static struct texture_pvm e102_pvms[] = {
    {"E102", &e102_texlist},
    {"E102BEAM", &e102beam_texlist},
    {"E102EFFECT", &e102effect_texlist},
    {"E102TIME", &e102time_texlist},
    {"E102HIT", &e102hit_texlist},
    {NULL, NULL},
};

static struct texture_pvm tikal_pvms[] = {
    {"TIKAL", &tikal_texlist},
    {NULL, NULL},
};

static struct texture_pvm *character_pvms[CHARACTER_COUNT] = {
    sonic_pvms, eggman_pvms, tails_pvms, knuckles_pvms,
    tikal_pvms, amy_pvms,    e102_pvms,  big_pvms,
};

#if REGION > REGION_JAPAN
/* a texture whose file a text language replaces: in that language,
 * load_texlist loads the texture named name from the file rename */
struct texture_rename {
    int language;
    char *name;
    char *rename;
};

static struct texture_rename texture_renames[] = {
    {TEXT_JAPANESE, RENAMED_TEXTURE, RENAMED_TEXTURE_FILE},
};

#endif
/* the acts' pvms. an act_textures takes count of them, from the one its
 * pvms points at */
static struct texture_pvm beach_act_pvms[] = {
    {"BEACH01", &beach_land0_texlist},
    {"BEACH02", &beach_land1_texlist},
    {"BEACH03", &beach_land2_texlist},
};

static struct texture_pvm windy_act_pvms[] = {
    {"WINDY01", &windy_land0_texlist},
    {"WINDY02", &windy_land1_texlist},
    {"WINDY03", &windy_land2_texlist},
};

static struct texture_pvm highway_act_pvms[] = {
    {"HIGHWAY01", &highway_land0_texlist},
    {"HIGHWAY02", &highway_land1_texlist},
    {"HIGHWAY03", &highway_land2_texlist},
};

static struct texture_pvm mountain_act_pvms[] = {
    {"MOUNTAIN01", &mountain_land0_texlist},
    {"MOUNTAIN02", &mountain_land1_texlist},
    {"MOUNTAIN03", &mountain_land2_texlist},
};

static struct texture_pvm sky_deck_act_pvms[] = {
    {"SKYDECK01", &skydeck01_texlist},
    {"SKYDECK02", &skydeck02_texlist},
    {"SKYDECK03", &skydeck03_texlist},
};

static struct texture_pvm ruin_act_pvms[] = {
    {"RUIN01", &ruin01_texlist},
    {"RUIN02", &ruin02_texlist},
    {"RUIN03", &ruin03_texlist},
};

static struct texture_pvm icecap_act_pvms[] = {
    {"ICECAP01", &icecap01_texlist},
    {"ICECAP02", &icecap02_texlist},
    {"ICECAP03", &icecap03_texlist},
    {"ICECAP02", &icecap02_texlist},
};

static struct texture_pvm casino_act_pvms[] = {
    {"CASINO01", &casino01_texlist},
    {"CASINO02", &casino02_texlist},
    {"CASINO03", &casino03_texlist},
    {"CASINO04", &casino04_texlist},
};

static struct texture_pvm station_square_act_pvms[] = {
    {"ADVSS00", &station_square_land0_texlist},
    {"ADVSS01", &station_square_land1_texlist},
    {"SS_CASINO", &ss_casino_texlist},
    {"SS_TRAIN", &ss_train_texlist},
    {"ADVSS02", &station_square_land2_texlist},
    {"ADVSS03", &station_square_land3_texlist},
    {"SS_BOAT", &ss_boat_texlist},
    {"ADVSS04", &station_square_land4_texlist},
    {"ADVSS05", &station_square_land5_texlist},
    {"SS_TWINS", &ss_twins_texlist},
};

static struct texture_pvm mystic_ruins_act_pvms[] = {
    {"ADV_MR00", &adv_mr00_texlist},       {"MR_SKY00", &mr_sky00_texlist},
    {"MR_TRAIN", &mr_train_texlist},       {"ADV_MR01", &adv_mr01_texlist},
    {"MR_SKY01", &mr_sky01_texlist},       {"ADV_MR02", &adv_mr02_texlist},
    {"MR_SKY02", &mr_sky02_texlist},       {"MR_PYRAMID", &mr_pyramid_texlist},
    {"MR_FINALEGG", &mr_finalegg_texlist}, {"ADV_MR03", &adv_mr03_texlist},
};

static struct texture_pvm past_act_pvms[] = {
    {"PAST00", &past00_texlist}, {"MR_SKY02", &sky_act0_texlist},
    {"PAST01", &past01_texlist}, {"MR_SKY00", &sky_act1_texlist},
    {"PAST02", &past02_texlist}, {"MR_SKY00", &sky_act1_texlist},
};

static struct act_textures beach_acts[] = {
    {STAGE_ACT(STAGE_BEACH, 0), 1, 0, &beach_act_pvms[0]},
    {STAGE_ACT(STAGE_BEACH, 1), 1, 0, &beach_act_pvms[1]},
    {STAGE_ACT(STAGE_BEACH, 2), 1, 0, &beach_act_pvms[2]},
};

static struct act_textures windy_acts[] = {
    {STAGE_ACT(STAGE_WINDY, 0), 1, 0, &windy_act_pvms[0]},
    {STAGE_ACT(STAGE_WINDY, 1), 1, 0, &windy_act_pvms[1]},
    {STAGE_ACT(STAGE_WINDY, 2), 1, 0, &windy_act_pvms[2]},
};

/* twinkle keeps its acts' pvms in its module */
static struct act_textures twinkle_acts[] = {
    {STAGE_ACT(STAGE_TWINKLE, 0), 2, 0, &twinkle_act_pvms[0]},
    {STAGE_ACT(STAGE_TWINKLE, 1), 5, 0, &twinkle_act_pvms[2]},
    {STAGE_ACT(STAGE_TWINKLE, 2), 2, 0, &twinkle_act_pvms[7]},
};

/* act_list leaves highway's acts out, so texture_load_act refuses them */
#ifdef NONMATCHING
/* GCC keeps the table nothing reads, as SHC does, so that highway's land
 * texlists' rows in config/1st_read/imports.txt bind in either build */
static struct act_textures highway_acts[3] __attribute__((used));
#endif
static struct act_textures highway_acts[] = {
    {STAGE_ACT(STAGE_HIGHWAY, 0), 1, 0, &highway_act_pvms[0]},
    {STAGE_ACT(STAGE_HIGHWAY, 1), 1, 0, &highway_act_pvms[1]},
    {STAGE_ACT(STAGE_HIGHWAY, 2), 1, 0, &highway_act_pvms[2]},
};

static struct act_textures mountain_acts[] = {
    {STAGE_ACT(STAGE_MOUNTAIN, 0), 1, 0, &mountain_act_pvms[0]},
    {STAGE_ACT(STAGE_MOUNTAIN, 1), 1, 0, &mountain_act_pvms[1]},
    {STAGE_ACT(STAGE_MOUNTAIN, 2), 1, 0, &mountain_act_pvms[2]},
};

static struct act_textures sky_deck_acts[] = {
    {STAGE_ACT(STAGE_SKY_DECK, 0), 1, 0, &sky_deck_act_pvms[0]},
    {STAGE_ACT(STAGE_SKY_DECK, 1), 1, 0, &sky_deck_act_pvms[1]},
    {STAGE_ACT(STAGE_SKY_DECK, 2), 1, 0, &sky_deck_act_pvms[2]},
};

static struct act_textures ruin_acts[] = {
    {STAGE_ACT(STAGE_RUIN, 0), 1, 0, &ruin_act_pvms[0]},
    {STAGE_ACT(STAGE_RUIN, 1), 1, 0, &ruin_act_pvms[1]},
    {STAGE_ACT(STAGE_RUIN, 2), 1, 0, &ruin_act_pvms[2]},
};

static struct act_textures icecap_acts[] = {
    {STAGE_ACT(STAGE_ICECAP, 0), 1, 0, &icecap_act_pvms[0]},
    {STAGE_ACT(STAGE_ICECAP, 1), 1, 0, &icecap_act_pvms[1]},
    {STAGE_ACT(STAGE_ICECAP, 2), 1, 0, &icecap_act_pvms[2]},
    {STAGE_ACT(STAGE_ICECAP, 3), 1, 0, &icecap_act_pvms[3]},
};

static struct act_textures casino_acts[] = {
    {STAGE_ACT(STAGE_CASINO, 0), 1, 0, &casino_act_pvms[0]},
    {STAGE_ACT(STAGE_CASINO, 1), 1, 0, &casino_act_pvms[1]},
    {STAGE_ACT(STAGE_CASINO, 2), 1, 0, &casino_act_pvms[2]},
    {STAGE_ACT(STAGE_CASINO, 3), 1, 0, &casino_act_pvms[3]},
};

static struct act_textures station_square_acts[] = {
    {STAGE_ACT(STAGE_STATION_SQUARE, 0), 1, 0, &station_square_act_pvms[0]},
    {STAGE_ACT(STAGE_STATION_SQUARE, 1), 3, 0, &station_square_act_pvms[1]},
    {STAGE_ACT(STAGE_STATION_SQUARE, 2), 1, 0, &station_square_act_pvms[4]},
    {STAGE_ACT(STAGE_STATION_SQUARE, 3), 2, 0, &station_square_act_pvms[5]},
    {STAGE_ACT(STAGE_STATION_SQUARE, 4), 1, 0, &station_square_act_pvms[7]},
    {STAGE_ACT(STAGE_STATION_SQUARE, 5), 2, 0, &station_square_act_pvms[8]},
};

/* the egg carrier's acts, outside and inside, with their pvms in ADV0100
 * and ADV0130 */
static struct act_textures adv0100_acts[] = {
    {STAGE_ACT(STAGE_EGG_CARRIER, 0), 1, 0, &egg_carrier_act_pvms[0]},
    {STAGE_ACT(STAGE_EGG_CARRIER, 1), 1, 0, &egg_carrier_act_pvms[1]},
    {STAGE_ACT(STAGE_EGG_CARRIER, 2), 1, 0, &egg_carrier_act_pvms[2]},
    {STAGE_ACT(STAGE_EGG_CARRIER, 3), 1, 0, &egg_carrier_act_pvms[3]},
    {STAGE_ACT(STAGE_EGG_CARRIER, 4), 1, 0, &egg_carrier_act_pvms[4]},
    {STAGE_ACT(STAGE_EGG_CARRIER, 5), 2, 0, &egg_carrier_act_pvms[5]},
    {STAGE_ACT(STAGE_EGG_CARRIER, 6), 1, 0, &egg_carrier_act_pvms[7]},
};

static struct act_textures adv0130_acts[] = {
    {STAGE_ACT(STAGE_EGG_CARRIER_INSIDE, 0), 1, 0,
     &egg_carrier_inside_act_pvms[0]},
    {STAGE_ACT(STAGE_EGG_CARRIER_INSIDE, 1), 1, 0,
     &egg_carrier_inside_act_pvms[1]},
    {STAGE_ACT(STAGE_EGG_CARRIER_INSIDE, 2), 2, 0,
     &egg_carrier_inside_act_pvms[2]},
    {STAGE_ACT(STAGE_EGG_CARRIER_INSIDE, 3), 1, 0,
     &egg_carrier_inside_act_pvms[4]},
    {STAGE_ACT(STAGE_EGG_CARRIER_INSIDE, 4), 2, 0,
     &egg_carrier_inside_act_pvms[5]},
    {STAGE_ACT(STAGE_EGG_CARRIER_INSIDE, 5), 1, 0,
     &egg_carrier_inside_act_pvms[7]},
};

static struct act_textures mystic_ruins_acts[] = {
    {STAGE_ACT(STAGE_MYSTIC_RUINS, 0), 3, 0, &mystic_ruins_act_pvms[0]},
    {STAGE_ACT(STAGE_MYSTIC_RUINS, 1), 2, 0, &mystic_ruins_act_pvms[3]},
    {STAGE_ACT(STAGE_MYSTIC_RUINS, 2), 4, 0, &mystic_ruins_act_pvms[5]},
    {STAGE_ACT(STAGE_MYSTIC_RUINS, 3), 1, 0, &mystic_ruins_act_pvms[9]},
};

static struct act_textures past_acts[] = {
    {STAGE_ACT(STAGE_PAST, 0), 2, 0, &past_act_pvms[0]},
    {STAGE_ACT(STAGE_PAST, 1), 2, 0, &past_act_pvms[2]},
    {STAGE_ACT(STAGE_PAST, 2), 2, 0, &past_act_pvms[4]},
};

/* the acts texture_load_act knows, to a null */
static struct act_textures *act_list[] = {
    &beach_acts[0],
    &beach_acts[1],
    &beach_acts[2],
    &windy_acts[0],
    &windy_acts[1],
    &windy_acts[2],
    &twinkle_acts[0],
    &twinkle_acts[1],
    &twinkle_acts[2],
    &mountain_acts[0],
    &mountain_acts[1],
    &mountain_acts[2],
    &sky_deck_acts[0],
    &sky_deck_acts[1],
    &sky_deck_acts[2],
    &ruin_acts[0],
    &ruin_acts[1],
    &ruin_acts[2],
    &icecap_acts[0],
    &icecap_acts[1],
    &icecap_acts[2],
    &icecap_acts[3],
    &casino_acts[0],
    &casino_acts[1],
    &casino_acts[2],
    &casino_acts[3],
    &shelter_acts[0],
    &shelter_acts[1],
    &shelter_acts[2],
    &shelter_acts[3],
    /* Chaos 7's act 0: chaos7_act_textures, in B_CHAOS7 */
    &chaos7_act_textures,
    &station_square_acts[0],
    &station_square_acts[1],
    &station_square_acts[2],
    &station_square_acts[3],
    &station_square_acts[4],
    &station_square_acts[5],
    &mystic_ruins_acts[0],
    &mystic_ruins_acts[1],
    &mystic_ruins_acts[2],
    &mystic_ruins_acts[3],
    &past_acts[0],
    &past_acts[1],
    &past_acts[2],
    &adv0100_acts[0],
    &adv0100_acts[1],
    &adv0100_acts[2],
    &adv0100_acts[3],
    &adv0100_acts[4],
    &adv0100_acts[5],
    &adv0100_acts[6],
    &adv0130_acts[0],
    &adv0130_acts[1],
    &adv0130_acts[2],
    &adv0130_acts[3],
    &adv0130_acts[4],
    &adv0130_acts[5],
    NULL,
};

#if REGION > REGION_JAPAN
/* njLoadTexture, with each texture that texture_renames names for the
 * current text language loaded from its file there. the list keeps its own
 * names afterwards */
static void load_texlist(NJS_TEXLIST *texlist)
{
    NJS_TEXNAME *renamed[TEXTURE_RENAMES];
    void *names[TEXTURE_RENAMES];
    NJS_TEXNAME *textures;
    int count;
    int renames;
    int i;
    int j;

    renames = 0;
    textures = texlist->textures;
    count = texlist->nbTexture;
    for (i = 0; i < count && renames < TEXTURE_RENAMES - 1; i++) {
        /* NOLINTNEXTLINE(clang-diagnostic-sign-compare) */
        for (j = 0; j < sizeof(texture_renames) / sizeof(texture_renames[0]);
             j++) {
            if (texture_renames[j].language == text_language &&
                strcmp(texture_renames[j].name, textures[i].filename) == 0) {
                renamed[renames] = &textures[i];
                names[renames] = textures[i].filename;
                textures[i].filename = texture_renames[j].rename;
                renames++;
                break;
            }
        }
    }
    njLoadTexture(texlist);
    while (renames-- != 0) {
        renamed[renames]->filename = names[renames];
    }
}

#endif
void texture_load_character(int character)
{
    struct texture_pvm *pvm = character_pvms[character];

    if (pvm == NULL) {
        return;
    }
    if (character_users[character] == 0) {
        for (; pvm->texlist != NULL; pvm++) {
            if (pvm->name == NULL) {
#if REGION <= REGION_JAPAN
                njLoadTexture(pvm->texlist);
#else
                load_texlist(pvm->texlist);
#endif
            } else {
                texture_load_pvm(pvm->name, pvm->texlist);
            }
        }
    }
    character_users[character]++;
}

void texture_release_character(int character)
{
    struct texture_pvm *pvm = character_pvms[character];

    if (pvm == NULL) {
        return;
    }
    if (character_users[character] == 1) {
        for (; pvm->texlist != NULL; pvm++) {
            njReleaseTexture(pvm->texlist);
        }
    }
    if (character_users[character] > 0) {
        character_users[character]--;
    }
}

void texture_release_characters(void)
{
    struct texture_pvm *pvm;
    int i;

    for (i = 0; i < CHARACTER_COUNT; i++) {
        pvm = character_pvms[i];
#if REGION <= REGION_JAPAN
        /* @hack redundant: an else after the continue, which loads the users
         * byte into R2 (MOV.B @R12,R2 at 0x8c09ea74); without it, R3 takes
         * it and 4 of 54 words differ */
#else
        /* @hack redundant: an else after the continue, which loads the users
         * byte into R2 (MOV.B @R13,R2 at 0x8c0990aa); without it, R3 takes
         * it and 4 of 47 words differ */
#endif
        if (pvm == NULL) {
            continue;
        } else if (character_users[i] > 0) {
            for (; pvm->texlist != NULL; pvm++) {
#if REGION > REGION_JAPAN
                /* @hack redundant: a read of the list that is never used,
                 * which keeps the users bytes' cursor in R13 (MOV.B @R13,R2
                 * at 0x8c0990aa); without it, R12 takes it and 6 of 47 words
                 * differ */
                (void)pvm->texlist;
#endif
                njReleaseTexture(pvm->texlist);
            }
        }
        character_users[i] = 0;
    }
}

#if REGION <= REGION_JAPAN
void texture_load_regular(int set)
{
    NJS_TEXLIST **slot = &texlist_slots[SLOT_REGULAR];
    struct texture_pvm *pvm = regular_sets[set];
    NJS_TEXLIST *texlist;
    NJS_TEXLIST **list;

    if (pvm == NULL) {
        *slot = NULL;
    } else {
        texlist = pvm->texlist;
        *slot = texlist;
        if (texlist != NULL) {
            if (pvm->name != NULL) {
                texture_load_pvm(pvm->name, texlist);
            } else {
                njLoadTexture(texlist);
            }
        }
        pvm++;
        /* @bug logic: list never advances, so each list after the
         * first goes to regular_texlists[0] (MOV.L R13,@R11 at 0x8c09eb3e),
         * and the null after the loop clears it (0x8c09eb48).
         * texture_release_regular then finds none of them */
        list = regular_texlists;
        texlist = pvm->texlist;
        while (texlist != NULL) {
            if (pvm->name != NULL) {
                texture_load_pvm(pvm->name, texlist);
            } else {
                njLoadTexture(texlist);
            }
            *list = texlist;
#ifdef NONMATCHING
            /* repairs the record the tag names: this side keeps each list
             * in an entry of its own, for texture_release_regular */
            list++;
#endif
            pvm++;
            texlist = pvm->texlist;
        }
        *list = NULL;
    }
}
#else
void texture_load_regular(int set)
{
    NJS_TEXLIST **slot = &texlist_slots[SLOT_REGULAR];
    struct texture_pvm *pvm = regular_sets[set];
    NJS_TEXLIST *texlist;
    NJS_TEXLIST **list;

    if (pvm == NULL) {
        *slot = NULL;
    } else {
        texlist = pvm->texlist;
        *slot = texlist;
        if (texlist != NULL) {
            if (pvm->name != NULL) {
                texture_load_pvm(pvm->name, texlist);
            } else {
                load_texlist(texlist);
            }
        }
        pvm++;
        /* @bug logic: list never advances, so each list after the
         * first goes to regular_texlists[0] (MOV.L R13,@R12 at 0x8c0991c6),
         * and the null after the loop clears it (0x8c0991d0).
         * texture_release_regular then finds none of them */
        list = regular_texlists;
        texlist = pvm->texlist;
        while (texlist != NULL) {
            if (pvm->name != NULL) {
                if (strcmp(pvm->name, "CON_REGULAR") == 0) {
                    if (text_language == TEXT_JAPANESE) {
                        texture_load_pvm(pvm->name, texlist);
                    } else {
                        texture_load_pvm(CON_REGULAR_LATIN, texlist);
                    }
                } else {
                    texture_load_pvm(pvm->name, texlist);
                }
            } else {
                load_texlist(texlist);
            }
            /* @hack redundant: a store never made, which orders the loads of
             * strcmp, the latin name and text_language into R10, R11 and R8
             * (from 0x8c099120); without it, 4 of 131 words differ */
            if (0) {
                *list = texlist;
            }
            *list = texlist;
#ifdef NONMATCHING
            /* repairs the record the tag names: this side keeps each list
             * in an entry of its own, for texture_release_regular */
            list++;
#endif
            pvm++;
            texlist = pvm->texlist;
        }
        /* @hack redundant: an empty block, which writes the null from R3
         * (MOV #0,R3 at 0x8c0991ce); without it, 2 of 131 words differ */
        if (0) {
        }
        *list = NULL;
    }
}
#endif

void texture_release_regular(void)
{
    NJS_TEXLIST **texlist;

    if (texlist_slots[SLOT_REGULAR] != NULL) {
        njReleaseTexture(texlist_slots[SLOT_REGULAR]);
        /* @hack spelling: *texlist_slots, which has SHC load the array's
         * address again, into R3, for the store (0x8c09eb6e); as
         * texlist_slots[SLOT_REGULAR], it stores through R14, which holds it
         * already, and 19 of 30 words differ */
        *texlist_slots = NULL;
    }
    for (texlist = regular_texlists; *texlist != NULL; texlist++) {
        njReleaseTexture(*texlist);
        *texlist = NULL;
    }
}

#if REGION <= REGION_JAPAN
void texture_load_stage(void)
{
    struct texture_pvm *pvm;
    Uint16 stage;
    int i;

    stage = STAGE_OF(stage_get_stage_act());
    pvm = stage_pvms[stage];
    /* once the current character's story has sunk the egg carrier, the
     * stage takes ADV0100's other list */
    if (stage == STAGE_EGG_CARRIER) {
        if (egg_carrier_has_sunk()) {
            pvm = egg_carrier_sea_pvms;
        }
    }
    if (pvm == NULL) {
        for (i = SLOT_STAGE; i < TEXLIST_SLOTS; i++) {
            texlist_slots[i] = NULL;
        }
        stage_texlists[0] = NULL;
    } else {
        for (i = SLOT_STAGE; i < TEXLIST_SLOTS; i++) {
            texlist_slots[i] = pvm->texlist;
            if (pvm->texlist != NULL) {
                if (pvm->name != NULL) {
                    texture_load_pvm(pvm->name, pvm->texlist);
                } else {
                    njLoadTexture(pvm->texlist);
                }
            }
            pvm++;
        }
        for (i = 0; pvm->texlist != NULL; i++) {
            stage_texlists[i] = pvm->texlist;
            if (pvm->name != NULL) {
                texture_load_pvm(pvm->name, pvm->texlist);
            } else {
                njLoadTexture(pvm->texlist);
            }
            pvm++;
        }
        stage_texlists[i] = NULL;
    }
}
#else
void texture_load_stage(void)
{
    struct texture_pvm *pvm;
    Uint16 stage;
    int i;

    stage = STAGE_OF(stage_get_stage_act());
    pvm = stage_pvms[stage];
    /* once the current character's story has sunk the egg carrier, the
     * stage takes ADV0100's other list */
    if (stage == STAGE_EGG_CARRIER) {
        if (egg_carrier_has_sunk()) {
            pvm = egg_carrier_sea_pvms;
        }
    }
    if (pvm == NULL) {
        for (i = SLOT_STAGE; i < TEXLIST_SLOTS; i++) {
            texlist_slots[i] = NULL;
        }
        stage_texlists[0] = NULL;
    } else {
        for (i = SLOT_STAGE; i < TEXLIST_SLOTS; i++) {
            texlist_slots[i] = pvm->texlist;
            if (pvm->texlist != NULL) {
                if (pvm->name != NULL) {
                    if (strcmp(pvm->name, "OBJ_AL_RACE") == 0) {
                        if (text_language == TEXT_JAPANESE) {
                            texture_load_pvm(pvm->name, pvm->texlist);
                        } else {
                            texture_load_pvm(OBJ_AL_RACE_LATIN, pvm->texlist);
                        }
                    } else {
                        texture_load_pvm(pvm->name, pvm->texlist);
                    }
                } else {
                    load_texlist(pvm->texlist);
                }
            }
            pvm++;
        }
        for (i = 0; pvm->texlist != NULL; i++) {
            stage_texlists[i] = pvm->texlist;
            if (pvm->name != NULL) {
                if (strcmp(pvm->name, "CHAO_HYOUJI") == 0) {
                    switch (text_language) {
                    case TEXT_JAPANESE:
                        texture_load_pvm("CHAO_HYOUJI", pvm->texlist);
                        break;
                    case TEXT_ENGLISH:
                        texture_load_pvm(CHAO_HYOUJI_ENGLISH, pvm->texlist);
                        break;
                    case TEXT_FRENCH:
                        texture_load_pvm(CHAO_HYOUJI_FRENCH, pvm->texlist);
                        break;
                    case TEXT_SPANISH:
                        texture_load_pvm(CHAO_HYOUJI_SPANISH, pvm->texlist);
                        break;
                    case TEXT_GERMAN:
                        texture_load_pvm(CHAO_HYOUJI_GERMAN, pvm->texlist);
                        break;
                    }
                } else {
                    texture_load_pvm(pvm->name, pvm->texlist);
                }
            } else {
                load_texlist(pvm->texlist);
            }
            pvm++;
        }
        stage_texlists[i] = NULL;
    }
}
#endif

Bool texture_set_regular(void)
{
    /* @hack spelling: the return of FALSE in an else, which puts njSetTexture's
     * call ahead of it (0x8c09ed2c); returned early, the call follows the
     * return and 14 of 19 words differ */
    if (texlist_slots[SLOT_REGULAR] != NULL) {
        njSetTexture(texlist_slots[SLOT_REGULAR]);
    } else {
        return FALSE;
    }
    return TRUE;
}

Bool texture_has_primary_stage_texlist(void)
{
    if (texlist_slots[SLOT_STAGE] != NULL) {
        return TRUE;
    }
    return FALSE;
}

Bool texture_set_stage(void)
{
    /* @hack spelling: the return of FALSE in an else, which puts njSetTexture's
     * call ahead of it (0x8c09ed92). returned early, the call follows the
     * return and 15 of 19 words differ */
    if (texlist_slots[SLOT_STAGE] != NULL) {
        njSetTexture(texlist_slots[SLOT_STAGE]);
    } else {
        return FALSE;
    }
    return TRUE;
}

void texture_release_stage(void)
{
    int i;

    for (i = SLOT_STAGE; i < TEXLIST_SLOTS; i++) {
        if (texlist_slots[i] == NULL) {
            continue;
        }
        njReleaseTexture(texlist_slots[i]);
        texlist_slots[i] = NULL;
    }
    i = 0;
    /* @bug logic: i never advances, so the loop releases and clears
     * stage_texlists[0] where it means each entry in turn, and the cleared
     * entry ends it (0x8c09ede8 to 0x8c09edf2). the stage's later lists
     * stay loaded */
    while (stage_texlists[i] != NULL) {
        njReleaseTexture(stage_texlists[i]);
        stage_texlists[i] = NULL;
#ifdef NONMATCHING
        /* repairs the release the tag names: this side goes on to each
         * entry */
        i++;
#endif
    }
}

#ifdef NONMATCHING
void texture_release_stage_within(const Uint8 *start, const Uint8 *end)
{
    int from;
    int to = 0;

    for (from = 0; stage_texlists[from] != NULL; from++) {
        NJS_TEXLIST *list = stage_texlists[from];
        const Uint8 *record = (const Uint8 *)list;
        const Uint8 *names = (const Uint8 *)list->textures;
        Uint32 names_size = list->nbTexture * sizeof(NJS_TEXNAME);

        /* njReleaseTexture reads the record and then its names, which GCC
         * needn't place beside it */
        if ((record < end && record + sizeof(*list) > start) ||
            (names < end && names + names_size > start)) {
            njReleaseTexture(list);
        } else {
            stage_texlists[to++] = list;
        }
    }
    stage_texlists[to] = NULL;
}
#endif

#ifdef NONMATCHING
/* whether textures are stage_act's. stage_act must be the current stage's
 * act, so that B_CHAOS7 is loaded when it is Chaos 7's. Chaos 7's textures
 * lie in B_CHAOS7, and while another module holds MODULE_AREA, their
 * address holds its bytes. so they are read only for Chaos 7's act. each of
 * the four walks of act_list reads them through this */
static Bool act_textures_match(struct act_textures *textures, Uint16 stage_act)
{
    if (textures == &chaos7_act_textures &&
        stage_act != STAGE_ACT(STAGE_CHAOS7, 0)) {
        return FALSE;
    }
    return textures->stage_act == stage_act;
}
#endif

Bool texture_load_act(Uint16 stage_act)
{
    struct act_textures **act;
    struct act_textures *textures;
    struct texture_pvm *pvm;
    int i;

    for (act = act_list; *act != NULL; act++) {
        textures = *act;
#ifdef NONMATCHING
        if (act_textures_match(textures, stage_act)) {
#else
        if (textures->stage_act == stage_act) {
#endif
            if (textures->users == 0) {
                pvm = textures->pvms;
                /* NOLINTNEXTLINE(bugprone-signed-char-misuse) */
                for (i = textures->count; i > 0; i--) {
                    texture_load_pvm(pvm->name, pvm->texlist);
                    pvm++;
                }
            }
            textures->users++;
            return TRUE;
        }
    }
    return FALSE;
}

Bool texture_act_in_use(Uint16 stage_act)
{
    struct act_textures **act;

    for (act = act_list; *act != NULL; act++) {
#ifdef NONMATCHING
        if (act_textures_match(*act, stage_act)) {
#else
        if ((*act)->stage_act == stage_act) {
#endif
            /* @hack redundant: the else after the return of TRUE, which has the
             * loop read the next entry into R3 (MOV.L @R5,R3 at 0x8c09eea2);
             * without it, R2 takes it and 2 of 23 words differ */
            if ((*act)->users > 0) {
                return TRUE;
            } else {
                return FALSE;
            }
        }
    }
    return FALSE;
}

Bool texture_release_act(Uint16 stage_act)
{
    struct act_textures **act;
    struct act_textures *textures;
    struct texture_pvm *pvm;
    int i;

    for (act = act_list; *act != NULL; act++) {
        textures = *act;
#ifdef NONMATCHING
        if (act_textures_match(textures, stage_act)) {
#else
        if (textures->stage_act == stage_act) {
#endif
            textures->users--;
            if (textures->users == 0) {
                pvm = textures->pvms;
                /* NOLINTNEXTLINE(bugprone-signed-char-misuse) */
                for (i = textures->count; i > 0; i--) {
                    njReleaseTexture(pvm->texlist);
                    pvm++;
                }
            } else if (textures->users < 0) {
                for (;;) {
                }
            }
            return TRUE;
        }
    }
    return FALSE;
}

void texture_release_acts(void)
{
    struct act_textures **act;
    struct act_textures *textures;
    struct texture_pvm *pvm;
    int i;

    for (act = act_list; *act != NULL; act++) {
        textures = *act;
#ifdef NONMATCHING
        /* Chaos 7's record is read only while the current stage is Chaos 7,
         * as act_textures_match says */
        if (textures == &chaos7_act_textures &&
            !act_textures_match(textures, stage_get_stage_act())) {
            continue;
        }
#endif
        if (textures->users != 0) {
            textures->users = 0;
            pvm = textures->pvms;
            /* NOLINTNEXTLINE(bugprone-signed-char-misuse) */
            for (i = textures->count; i > 0; i--) {
                njReleaseTexture(pvm->texlist);
                pvm++;
            }
        }
    }
}

void texture_load_pvm(char *name, NJS_TEXLIST *texlist)
{
    NJS_TEXLIST loaded;
    /* @bug memory: names takes 14,336 bytes of a stack that strt2.c gives
     * 13,312, from STACK_BOTTOM up to STACK_TOP. the frame's 14,360 bytes
     * (R14, PR and the ADD R0,R15 of 14,352 at 0x8c09efa6) reach below the
     * stack's bottom from any depth, and names starts at its foot (R15 + 8,
     * at 0x8c09efae), so the load writes the archive's first names below
     * the stack */
#ifdef NONMATCHING
    /* repairs the names the tag names: this side's scratch names share one
     * name's room, which each of the archive's names takes in turn, and
     * which nothing reads */
    char names[PVM_NAME_SIZE];
#else
    char names[PVM_TEXTURES * PVM_NAME_SIZE];
#endif
    NJS_TEXNAME *textures;
    int count;
    int i;

#ifdef NONMATCHING
    /* the list as njSetPvmTextureList sets it, but for each name's room.
     * nbTexture takes PVM_TEXTURES, as the native slice's loader reads it */
    loaded.textures = pvm_textures;
    loaded.nbTexture = PVM_TEXTURES;
    for (i = 0; i < PVM_TEXTURES; i++) {
        pvm_textures[i].filename = names;
    }
#else
    njSetPvmTextureList(&loaded, pvm_textures, names, PVM_TEXTURES);
#endif
    /* @bug logic: load_prs's result goes unread (the BSR at 0x8c09efc2), so
     * where the file didn't open the loop below copies what an earlier load
     * left in pvm_textures into texlist, as this file's textures */
    load_prs(name, &loaded);
    count = texlist->nbTexture;
    textures = texlist->textures;
    for (i = 0; i < count; i++) {
        textures[i].texaddr = pvm_textures[i].texaddr;
        textures[i].attr = pvm_textures[i].attr;
    }
}

/* load name.PRS into texlist, as texture_load_pvm says. -1 when every
 * open fails, and njLoadTexturePvmMemory's result otherwise */
static Sint32 load_prs(char *name, NJS_TEXLIST *texlist)
{
    char path[256];
    Sint32 size;
    GDFS gdfs;
    Sint32 sectors;
    Uint8 *file;
    int tries;
    int i;

    sprintf(path, "%s.PRS", name);
    for (tries = TRIES; tries > 0; tries--) {
        gdfs = gdFsOpen(path, NULL);
        if (gdfs != NULL) {
            break;
        }
        for (i = 0; i < OPEN_WAIT; i++) {
#ifdef NONMATCHING
            /* GCC deletes an empty loop, so the asm keeps the wait between
             * tries */
            __asm__ volatile("");
#endif
        }
    }
    if (gdfs == NULL) {
#ifdef NONMATCHING
        /* repairs the copy texture_load_pvm's tag names: without its file
         * the list has no textures of its own, so this side doesn't go on
         * from one that won't open */
        loader_failed("OPEN", path, 0);
#endif
        return -1;
    }
    /* @bug logic: the file is decoded whether or not it was read. the size
     * query's result goes unread (the JSR at 0x8c09f084). the loop ends
     * after TRIES failed reads as it does at a read that worked (the BT at
     * 0x8c09f0b4 falls through to 0x8c09f0b6), and prs_decompress decodes
     * what the room held (the JSR at 0x8c09f0c0). a read that fails can
     * leave its request running, which each later try and the decode then
     * share the room with */
#ifdef NONMATCHING
    /* repairs the decode the tag names: this side goes on only from a size
     * and a read that worked, each try made once the one before has ended */
    if (!gdFsGetFileSize(gdfs, &size)) {
        loader_failed("SIZE", path, 0);
    }
    sectors = SECTORS(size);
    file = WORK_AREA_END - FILE_ROOM(size);
    loader_must_read_tries(gdfs, path, sectors, file, TRIES);
#else
#if REGION > REGION_JAPAN
    /* @hack redundant: a close that never runs. its record for gdFsClose's
     * address tips the allocator's tie between sectors and gdFsRead's
     * address, so that sectors takes R11 and gdFsRead R10 (MOV.L @R15,R11
     * at 0x8c09981a); without it, 7 of 91 words differ */
    if (0) {
        gdFsClose(gdfs);
    }
#endif
    gdFsGetFileSize(gdfs, &size);
    sectors = SECTORS(size);
    file = WORK_AREA_END - FILE_ROOM(size);
    for (tries = TRIES; tries > 0; tries--) {
        if (gdFsRead(gdfs, sectors, file) == GDD_ERR_OK) {
            break;
        }
    }
#endif
    gdFsClose(gdfs);
    prs_decompress(file, WORK_AREA);
    return njLoadTexturePvmMemory(WORK_AREA, texlist);
}

Sint32 texture_load_prs_file(char *name, NJS_TEXLIST *texlist)
{
#if REGION > REGION_JAPAN
    NJS_TEXLIST loaded;
#ifdef NONMATCHING
    /* The scratch list retains this shared filename between calls. */
    static char names[PVM_NAME_SIZE];
#else
    char names[PVM_TEXTURES * PVM_NAME_SIZE];
#endif
    NJS_TEXNAME *textures;
    int count;
#endif
    Sint32 size;
    GDFS gdfs;
    Sint32 sectors;
    Uint8 *file;
    int tries;
    int i;

    for (tries = TRIES; tries > 0; tries--) {
        gdfs = gdFsOpen(name, NULL);
        if (gdfs != NULL) {
            break;
        }
        for (i = 0; i < OPEN_WAIT; i++) {
#ifdef NONMATCHING
            /* GCC deletes an empty loop, so the asm keeps the wait between
             * tries */
            __asm__ volatile("");
#endif
        }
    }
    if (gdfs == NULL) {
#ifdef NONMATCHING
        /* as in load_prs: this side doesn't go on from a file that won't
         * open */
        loader_failed("OPEN", name, 0);
#endif
        return -1;
    }
    /* @bug logic: the file is decoded whether or not it was read, as in
     * load_prs: the size query's result goes unread (the JSR at
     * 0x8c09f164), the loop ends after TRIES failed reads as at a read that
     * worked (the BT at 0x8c09f194 falls through to 0x8c09f196), and
     * prs_decompress decodes what the room held (the JSR at 0x8c09f1a0) */
#ifdef NONMATCHING
    /* repairs the decode the tag names, as load_prs's does */
    if (!gdFsGetFileSize(gdfs, &size)) {
        loader_failed("SIZE", name, 0);
    }
    sectors = SECTORS(size);
    file = WORK_AREA - FILE_ROOM(size);
    loader_must_read_tries(gdfs, name, sectors, file, TRIES);
#else
    gdFsGetFileSize(gdfs, &size);
    sectors = SECTORS(size);
    file = WORK_AREA - FILE_ROOM(size);
#if REGION <= REGION_JAPAN
    for (tries = TRIES; tries > 0; tries--) {
        if (gdFsRead(gdfs, sectors, file) == GDD_ERR_OK) {
            break;
        }
    }
#else
    /* @hack spelling: the read loop as a test and a do-while, which puts
     * file in R13 and tries in R12 (the ADD #-1,R12 at 0x8c099932); as the
     * for loop of load_prs, the two trade registers and 7 of 185 words
     * differ */
    tries = TRIES;
    if (tries > 0) {
        do {
            if (gdFsRead(gdfs, sectors, file) == GDD_ERR_OK) {
                break;
            }
            tries--;
        } while (tries > 0);
    }
#endif
#endif
    gdFsClose(gdfs);
    prs_decompress(file, MODULE_AREA);
#if REGION <= REGION_JAPAN
    return njLoadTexturePvmMemory(MODULE_AREA, texlist);
#else
    /* the archive loads into the scratch list, as texture_load_pvm's does,
     * and texlist takes each texture's address and attributes from it */
#ifdef NONMATCHING
    memset(pvm_textures, 0, sizeof(pvm_textures));
    loaded.textures = pvm_textures;
    loaded.nbTexture = PVM_TEXTURES;
    for (i = 0; i < PVM_TEXTURES; i++) {
        pvm_textures[i].filename = names;
    }
#else
    /* @hack redundant: a read of the first texture's name that is never
     * used, which puts the copy loop's count in R6 and textures in R7 (the
     * MOV.L @(4,R6),R6 at 0x8c099974); without it, 15 of 185 words differ */
    (void)pvm_textures->filename;
    njSetPvmTextureList(&loaded, pvm_textures, names, PVM_TEXTURES);
#endif
#ifdef NONMATCHING
    /* The PVM reader replaces nbTexture with the header count before
     * filling the list. Check its capacity before it writes any entries. */
    Uint32 entries = MODULE_AREA[10] | ((Uint32)MODULE_AREA[11] << 8);
    Sint32 result;

    if (entries < texlist->nbTexture || entries > PVM_TEXTURES) {
        return -1;
    }
    result = njLoadTexturePvmMemory(MODULE_AREA, &loaded);
    if (result <= 0 || loaded.nbTexture < texlist->nbTexture) {
        return -1;
    }
#else
    njLoadTexturePvmMemory(MODULE_AREA, &loaded);
#endif
    count = texlist->nbTexture;
    textures = texlist->textures;
    for (i = 0; i < count; i++) {
        textures[i].texaddr = pvm_textures[i].texaddr;
        textures[i].attr = pvm_textures[i].attr;
    }
#ifdef NONMATCHING
    /* Return the same status as the JP path. */
    return result;
#else
    /* @hack spelling: no return value is set. no caller in the sources
     * reads the result, and with return 0, texture.c's object no longer
     * matches; count unmeasured */
    /* NOLINTBEGIN(clang-diagnostic-return-type) */
#endif
#endif
}
#if REGION > REGION_JAPAN
/* NOLINTEND(clang-diagnostic-return-type) */
#endif
