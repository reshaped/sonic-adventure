/* each character's tutorial pages, and the page task that shows and turns
 * them. a page draws its pictures from up to two texlists. the second is
 * the character's own, and the first, for every character but Sonic, is
 * Sonic's */
#include <ninja.h>
#include <sg_xpt.h>

#include "draw/screen.h"
#include "progress/progress.h"
#include "summary/tutorial.h"
#if REGION > REGION_JAPAN
#include "system/language.h"
#endif
#include "system/task.h"
#include "system/texture.h"

#define TEXT_1_LENGTH 7
#define TEXT_2_LENGTH 7
#define TEXT_3_LENGTH 7
#define TEXT_4_LENGTH 7
#define TEXT_5_LENGTH 7
#define TEXT_6_LENGTH 7
#define TEXT_7_LENGTH 7
#define TEXT_8_LENGTH 7
#define TEXT_9_LENGTH 7
#define TEXT_10_LENGTH 7
#define TEXT_11_LENGTH 7
#define TEXT_12_LENGTH 7
#define TEXT_13_LENGTH 7
#define TEXT_14_LENGTH 7
#define TEXT_15_LENGTH 7
#define TEXT_16_LENGTH 7
#define TEXT_17_LENGTH 7
#define TEXT_18_LENGTH 7
#define TEXT_19_LENGTH 7
#define TEXT_20_LENGTH 7
#define TEXT_21_LENGTH 7
#define TEXT_22_LENGTH 7
#define TEXT_23_LENGTH 7
#define TEXT_24_LENGTH 7
#define TEXT_25_LENGTH 7
#define TEXT_26_LENGTH 7
#define TEXT_27_LENGTH 7
#define TEXT_28_LENGTH 7
#define TEXT_29_LENGTH 7
#define TEXT_30_LENGTH 7
#define TEXT_31_LENGTH 7
#if REGION <= REGION_JAPAN
#define TEXT_32_LENGTH 7
#else
#define TEXT_32_LENGTH 8
#endif
#define TEXT_33_LENGTH 7
#define TEXT_34_LENGTH 7
#define TEXT_35_LENGTH 7
#define TEXT_36_LENGTH 7
#define TEXT_37_LENGTH 7
#define TEXT_38_LENGTH 7
#define TEXT_39_LENGTH 7
#define TEXT_40_LENGTH 7
#define TEXT_41_LENGTH 7
#define TEXT_42_LENGTH 7
#define TEXT_43_LENGTH 7
#define TEXT_44_LENGTH 7
#define TEXT_45_LENGTH 7
#define TEXT_46_LENGTH 7
#define TEXT_47_LENGTH 7
#define TEXT_48_LENGTH 7
#if REGION <= REGION_JAPAN
#define TEXT_49_LENGTH 9
#else
#define TEXT_49_LENGTH 7
#endif
#define TEXT_50_LENGTH 7
#define TEXT_51_LENGTH 7
#define TEXT_52_LENGTH 7
#define TEXT_53_LENGTH 7
#define TEXT_54_LENGTH 7
#define TEXT_55_LENGTH 7
#define TEXT_56_LENGTH 7
#define TEXT_57_LENGTH 7
#define TEXT_58_LENGTH 7
#define TEXT_59_LENGTH 7
#define TEXT_60_LENGTH 7
#define TEXT_61_LENGTH 7
#define TEXT_62_LENGTH 7
#define TEXT_63_LENGTH 7
#define TEXT_64_LENGTH 7
#define TEXT_65_LENGTH 7
#define TEXT_66_LENGTH 7
#define TEXT_67_LENGTH 7
#define TEXT_68_LENGTH 7
#define TEXT_69_LENGTH 7
#define TEXT_70_LENGTH 7
#define TEXT_71_LENGTH 7
#define TEXT_72_LENGTH 7
#define TEXT_73_LENGTH 7
#define TEXT_74_LENGTH 7
#define TEXT_75_LENGTH 7
#define TEXT_76_LENGTH 7
#define TEXT_77_LENGTH 7
#define TEXT_78_LENGTH 7
#define TEXT_79_LENGTH 7
#define TEXT_80_LENGTH 7
#define TEXT_81_LENGTH 7
#define TEXT_82_LENGTH 7
#define TEXT_83_LENGTH 7
#define TEXT_84_LENGTH 7
#define TEXT_85_LENGTH 7
#define TEXT_86_LENGTH 7
#define TEXT_87_LENGTH 7
#define TEXT_88_LENGTH 7
#define TEXT_89_LENGTH 7
#define TEXT_90_LENGTH 7
#define TEXT_91_LENGTH 7
#define TEXT_92_LENGTH 7
#define TEXT_93_LENGTH 7
#define TEXT_94_LENGTH 7
#define TEXT_95_LENGTH 7
#if REGION <= REGION_JAPAN
#define TEXT_96_LENGTH 6
#define TEXT_97_LENGTH 8
#define TEXT_98_LENGTH 7
#define TEXT_99_LENGTH 7
#define TEXT_100_LENGTH 7
#else
#define TEXT_96_LENGTH 7
#define TEXT_97_LENGTH 7
#define TEXT_98_LENGTH 7
#define TEXT_99_LENGTH 6
#define TEXT_100_LENGTH 8
#endif
#define TEXT_101_LENGTH 7
#define TEXT_102_LENGTH 7
#define TEXT_103_LENGTH 7
#define TEXT_104_LENGTH 7
#define TEXT_105_LENGTH 7
#define TEXT_106_LENGTH 7
#define TEXT_107_LENGTH 7
#define TEXT_108_LENGTH 7
#define TEXT_109_LENGTH 7
#define TEXT_110_LENGTH 7
#define TEXT_111_LENGTH 7
#define TEXT_112_LENGTH 7
#define TEXT_113_LENGTH 7
#define TEXT_114_LENGTH 7
#define TEXT_115_LENGTH 7
#define TEXT_116_LENGTH 7
#define TEXT_117_LENGTH 7
#define TEXT_118_LENGTH 7
#define TEXT_119_LENGTH 7
#define TEXT_120_LENGTH 7
#if REGION <= REGION_JAPAN
#define TEXT_121_LENGTH 12
#define TEXT_122_LENGTH 12
#define TEXT_123_LENGTH 7
#define TEXT_124_LENGTH 7
#define TEXT_125_LENGTH 7
#else
#define TEXT_121_LENGTH 7
#define TEXT_122_LENGTH 7
#define TEXT_123_LENGTH 7
#define TEXT_124_LENGTH 12
#define TEXT_125_LENGTH 12
#endif
#define TEXT_126_LENGTH 7
#define TEXT_127_LENGTH 7
#define TEXT_128_LENGTH 7
#define TEXT_129_LENGTH 7
#define TEXT_130_LENGTH 7
#define TEXT_131_LENGTH 7
#define TEXT_132_LENGTH 7
#define TEXT_133_LENGTH 7
#define TEXT_134_LENGTH 7
#define TEXT_135_LENGTH 7
#define TEXT_136_LENGTH 7
#define TEXT_137_LENGTH 7
#define TEXT_138_LENGTH 7
#define TEXT_139_LENGTH 7
#define TEXT_140_LENGTH 7
#define TEXT_141_LENGTH 7
#define TEXT_142_LENGTH 7
#define TEXT_143_LENGTH 7
#define TEXT_144_LENGTH 7
#define TEXT_145_LENGTH 7
#define TEXT_146_LENGTH 7
#define TEXT_147_LENGTH 7
#define TEXT_148_LENGTH 7
#define TEXT_149_LENGTH 7
#define TEXT_150_LENGTH 7
#define TEXT_151_LENGTH 7
#define TEXT_152_LENGTH 7
#define TEXT_153_LENGTH 7
#if REGION <= REGION_JAPAN
#include "summary/tutorial/text.inc"
#else
#define TEXT_154_LENGTH 7
#define TEXT_155_LENGTH 7
#define TEXT_156_LENGTH 7
#define TEXT_157_LENGTH 8
#define TEXT_158_LENGTH 15
#define TEXT_159_LENGTH 15
#define TEXT_160_LENGTH 18
#define TEXT_161_LENGTH 13
#define TEXT_162_LENGTH 13
#define TEXT_163_LENGTH 14
#define TEXT_164_LENGTH 13
#define TEXT_165_LENGTH 13
#define TEXT_166_LENGTH 16
#define TEXT_167_LENGTH 11
#define TEXT_168_LENGTH 11
#define TEXT_169_LENGTH 12
#define TEXT_170_LENGTH 15
#define TEXT_171_LENGTH 15
#define TEXT_172_LENGTH 18
#define TEXT_173_LENGTH 13
#define TEXT_174_LENGTH 13
#define TEXT_175_LENGTH 14
#define TEXT_176_LENGTH 15
#define TEXT_177_LENGTH 15
#define TEXT_178_LENGTH 18
#define TEXT_179_LENGTH 13
#define TEXT_180_LENGTH 13
#define TEXT_181_LENGTH 14
#define TEXT_182_LENGTH 15
#define TEXT_183_LENGTH 15
#define TEXT_184_LENGTH 18
#define TEXT_185_LENGTH 13
#define TEXT_186_LENGTH 13
#define TEXT_187_LENGTH 14
#include "summary/tutorial/text.inc"
#include "summary/tutorial/values.inc"
#endif

/* a page's flag when it always shows */
#define PAGE_ALWAYS 0xffff

struct tutorial_page {
#if REGION > REGION_JAPAN
    Uint16 x, y; /* the page's top left on the screen */
#endif
    Uint16 flag; /* the event flag that shows the page, or PAGE_ALWAYS */
    /* the page's size in dots, unscaled. its box reaches 16 dots past each
     * edge */
    Uint16 width, height;
    Uint16 unk_06;
    /* the page's picture from each of the tutorial's texlists, or null */
    struct screen_parts *parts[2];
};

/* a story's tutorial: count pages, the two texlists they draw from, and
 * the PVM each texlist loads from. a null texlist draws nothing, and a
 * texlist loads only with its file */
struct tutorial {
    Uint16 count;
    /* how many of the pages, from the first, are controls pages */
    Uint16 controls;
    struct tutorial_page *pages;
    NJS_TEXLIST *texlists[2];
    char *files[2];
};

/* the page task's record, in task->extra */
struct tutorial_pager {
    int unk_00;
    enum tutorial_edge edge;
    int page; /* the page shown */
    int next; /* the page a turn shows once the page shown has closed */
    struct tutorial *tutorial;
    /* the part of its height a page loses or gains each step of a turn */
    Float speed;
    Sint8 past_controls; /* 1 while the page shown is a game page, else 0 */
    Sint8 unk_19;
};

/* the colors of the translucent blue box behind the page, at its top and
 * at its bottom */
#define BOX_TOP 0xc0002e67
#define BOX_BOTTOM 0xc0117bff

/* where the pages show when tutorial_create gets no pos */
static const NJS_POINT3 tutorial_pos = {200.0F, 96.0F, 10000.0F};

/* the page task's tutorial, which tutorial_create keeps in the work's
 * vars.p[2] as well as in the pager */
#define TUTORIAL(work) ((struct tutorial *)(work)->vars.p[2])

#if REGION <= REGION_JAPAN
/* each character's own PVM, by story. nothing reads them */
static char *tutorial_files[TUTORIALS] = {
    "tutomsg_sonic", "tutomsg_tails", "tutomsg_knuckles",
    "tutomsg_amy",   "tutomsg_big",   "tutomsg_e102",
};
static NJS_TEXNAME tutomsg_sonic_textures[31] = {
    {TEXT_1, 0, 0},  {TEXT_2, 0, 0},  {TEXT_3, 0, 0},  {TEXT_4, 0, 0},
    {TEXT_5, 0, 0},  {TEXT_6, 0, 0},  {TEXT_7, 0, 0},  {TEXT_8, 0, 0},
    {TEXT_9, 0, 0},  {TEXT_10, 0, 0}, {TEXT_11, 0, 0}, {TEXT_12, 0, 0},
    {TEXT_13, 0, 0}, {TEXT_14, 0, 0}, {TEXT_15, 0, 0}, {TEXT_16, 0, 0},
    {TEXT_17, 0, 0}, {TEXT_18, 0, 0}, {TEXT_19, 0, 0}, {TEXT_20, 0, 0},
    {TEXT_21, 0, 0}, {TEXT_22, 0, 0}, {TEXT_23, 0, 0}, {TEXT_24, 0, 0},
    {TEXT_25, 0, 0}, {TEXT_26, 0, 0}, {TEXT_27, 0, 0}, {TEXT_28, 0, 0},
    {TEXT_29, 0, 0}, {TEXT_30, 0, 0}, {TEXT_31, 0, 0},
};
#else
static NJS_TEXNAME tutomsg_sonic_textures[32] = {
    {TEXT_1, 0, 0},  {TEXT_2, 0, 0},  {TEXT_3, 0, 0},  {TEXT_4, 0, 0},
    {TEXT_5, 0, 0},  {TEXT_6, 0, 0},  {TEXT_7, 0, 0},  {TEXT_8, 0, 0},
    {TEXT_9, 0, 0},  {TEXT_10, 0, 0}, {TEXT_11, 0, 0}, {TEXT_12, 0, 0},
    {TEXT_13, 0, 0}, {TEXT_14, 0, 0}, {TEXT_15, 0, 0}, {TEXT_16, 0, 0},
    {TEXT_17, 0, 0}, {TEXT_18, 0, 0}, {TEXT_19, 0, 0}, {TEXT_20, 0, 0},
    {TEXT_21, 0, 0}, {TEXT_22, 0, 0}, {TEXT_23, 0, 0}, {TEXT_24, 0, 0},
    {TEXT_25, 0, 0}, {TEXT_26, 0, 0}, {TEXT_27, 0, 0}, {TEXT_28, 0, 0},
    {TEXT_29, 0, 0}, {TEXT_30, 0, 0}, {TEXT_31, 0, 0}, {TEXT_32, 0, 0},
};
#endif
static NJS_TEXLIST tutomsg_sonic_texlist = {
#include "summary/tutorial/tutomsg_sonic_texlist.inc"
};
#if REGION <= REGION_JAPAN
static NJS_TEXNAME tutomsg_tails_textures[17] = {
    {TEXT_32, 0, 0}, {TEXT_33, 0, 0}, {TEXT_34, 0, 0}, {TEXT_35, 0, 0},
    {TEXT_36, 0, 0}, {TEXT_37, 0, 0}, {TEXT_38, 0, 0}, {TEXT_39, 0, 0},
    {TEXT_40, 0, 0}, {TEXT_41, 0, 0}, {TEXT_42, 0, 0}, {TEXT_43, 0, 0},
    {TEXT_44, 0, 0}, {TEXT_45, 0, 0}, {TEXT_46, 0, 0}, {TEXT_47, 0, 0},
    {TEXT_48, 0, 0},
};
#else
static NJS_TEXNAME tutomsg_tails_textures[19] = {
    {TEXT_33, 0, 0}, {TEXT_34, 0, 0}, {TEXT_35, 0, 0}, {TEXT_36, 0, 0},
    {TEXT_37, 0, 0}, {TEXT_38, 0, 0}, {TEXT_39, 0, 0}, {TEXT_40, 0, 0},
    {TEXT_41, 0, 0}, {TEXT_42, 0, 0}, {TEXT_43, 0, 0}, {TEXT_44, 0, 0},
    {TEXT_45, 0, 0}, {TEXT_46, 0, 0}, {TEXT_47, 0, 0}, {TEXT_48, 0, 0},
    {TEXT_49, 0, 0}, {TEXT_50, 0, 0}, {TEXT_51, 0, 0},
};
#endif
static NJS_TEXLIST tutomsg_tails_texlist = {
#include "summary/tutorial/tutomsg_tails_texlist.inc"
};
#if REGION <= REGION_JAPAN
static NJS_TEXNAME tutomsg_knuckles_textures[27] = {
    {TEXT_49, 0, 0}, {TEXT_50, 0, 0}, {TEXT_51, 0, 0}, {TEXT_52, 0, 0},
    {TEXT_53, 0, 0}, {TEXT_54, 0, 0}, {TEXT_55, 0, 0}, {TEXT_56, 0, 0},
    {TEXT_57, 0, 0}, {TEXT_58, 0, 0}, {TEXT_59, 0, 0}, {TEXT_60, 0, 0},
    {TEXT_61, 0, 0}, {TEXT_62, 0, 0}, {TEXT_63, 0, 0}, {TEXT_64, 0, 0},
    {TEXT_65, 0, 0}, {TEXT_66, 0, 0}, {TEXT_67, 0, 0}, {TEXT_68, 0, 0},
    {TEXT_69, 0, 0}, {TEXT_70, 0, 0}, {TEXT_71, 0, 0}, {TEXT_72, 0, 0},
    {TEXT_73, 0, 0}, {TEXT_74, 0, 0}, {TEXT_75, 0, 0},
};
#else
static NJS_TEXNAME tutomsg_knuckles_textures[27] = {
    {TEXT_52, 0, 0}, {TEXT_53, 0, 0}, {TEXT_54, 0, 0}, {TEXT_55, 0, 0},
    {TEXT_56, 0, 0}, {TEXT_57, 0, 0}, {TEXT_58, 0, 0}, {TEXT_59, 0, 0},
    {TEXT_60, 0, 0}, {TEXT_61, 0, 0}, {TEXT_62, 0, 0}, {TEXT_63, 0, 0},
    {TEXT_64, 0, 0}, {TEXT_65, 0, 0}, {TEXT_66, 0, 0}, {TEXT_67, 0, 0},
    {TEXT_68, 0, 0}, {TEXT_69, 0, 0}, {TEXT_70, 0, 0}, {TEXT_71, 0, 0},
    {TEXT_72, 0, 0}, {TEXT_73, 0, 0}, {TEXT_74, 0, 0}, {TEXT_75, 0, 0},
    {TEXT_76, 0, 0}, {TEXT_77, 0, 0}, {TEXT_78, 0, 0},
};
#endif
static NJS_TEXLIST tutomsg_knuckles_texlist = {
#include "summary/tutorial/tutomsg_knuckles_texlist.inc"
};
#if REGION <= REGION_JAPAN
static NJS_TEXNAME tutomsg_amy_textures[20] = {
    {TEXT_76, 0, 0}, {TEXT_77, 0, 0}, {TEXT_78, 0, 0}, {TEXT_79, 0, 0},
    {TEXT_80, 0, 0}, {TEXT_81, 0, 0}, {TEXT_82, 0, 0}, {TEXT_83, 0, 0},
    {TEXT_84, 0, 0}, {TEXT_85, 0, 0}, {TEXT_86, 0, 0}, {TEXT_87, 0, 0},
    {TEXT_88, 0, 0}, {TEXT_89, 0, 0}, {TEXT_90, 0, 0}, {TEXT_91, 0, 0},
    {TEXT_92, 0, 0}, {TEXT_93, 0, 0}, {TEXT_94, 0, 0}, {TEXT_95, 0, 0},
};
#else
static NJS_TEXNAME tutomsg_amy_textures[20] = {
    {TEXT_79, 0, 0}, {TEXT_80, 0, 0}, {TEXT_81, 0, 0}, {TEXT_82, 0, 0},
    {TEXT_83, 0, 0}, {TEXT_84, 0, 0}, {TEXT_85, 0, 0}, {TEXT_86, 0, 0},
    {TEXT_87, 0, 0}, {TEXT_88, 0, 0}, {TEXT_89, 0, 0}, {TEXT_90, 0, 0},
    {TEXT_91, 0, 0}, {TEXT_92, 0, 0}, {TEXT_93, 0, 0}, {TEXT_94, 0, 0},
    {TEXT_95, 0, 0}, {TEXT_96, 0, 0}, {TEXT_97, 0, 0}, {TEXT_98, 0, 0},
};
#endif
static NJS_TEXLIST tutomsg_amy_texlist = {
#include "summary/tutorial/tutomsg_amy_texlist.inc"
};
#if REGION <= REGION_JAPAN
static NJS_TEXNAME tutomsg_e102_textures[25] = {
    {TEXT_96, 0, 0},  {TEXT_97, 0, 0},  {TEXT_98, 0, 0},  {TEXT_99, 0, 0},
    {TEXT_100, 0, 0}, {TEXT_101, 0, 0}, {TEXT_102, 0, 0}, {TEXT_103, 0, 0},
    {TEXT_104, 0, 0}, {TEXT_105, 0, 0}, {TEXT_106, 0, 0}, {TEXT_107, 0, 0},
    {TEXT_108, 0, 0}, {TEXT_109, 0, 0}, {TEXT_110, 0, 0}, {TEXT_111, 0, 0},
    {TEXT_112, 0, 0}, {TEXT_113, 0, 0}, {TEXT_114, 0, 0}, {TEXT_115, 0, 0},
    {TEXT_116, 0, 0}, {TEXT_117, 0, 0}, {TEXT_118, 0, 0}, {TEXT_119, 0, 0},
    {TEXT_120, 0, 0},
};
#else
static NJS_TEXNAME tutomsg_e102_textures[25] = {
    {TEXT_99, 0, 0},  {TEXT_100, 0, 0}, {TEXT_101, 0, 0}, {TEXT_102, 0, 0},
    {TEXT_103, 0, 0}, {TEXT_104, 0, 0}, {TEXT_105, 0, 0}, {TEXT_106, 0, 0},
    {TEXT_107, 0, 0}, {TEXT_108, 0, 0}, {TEXT_109, 0, 0}, {TEXT_110, 0, 0},
    {TEXT_111, 0, 0}, {TEXT_112, 0, 0}, {TEXT_113, 0, 0}, {TEXT_114, 0, 0},
    {TEXT_115, 0, 0}, {TEXT_116, 0, 0}, {TEXT_117, 0, 0}, {TEXT_118, 0, 0},
    {TEXT_119, 0, 0}, {TEXT_120, 0, 0}, {TEXT_121, 0, 0}, {TEXT_122, 0, 0},
    {TEXT_123, 0, 0},
};
#endif
static NJS_TEXLIST tutomsg_e102_texlist = {
#include "summary/tutorial/tutomsg_e102_texlist.inc"
};
#if REGION <= REGION_JAPAN
static NJS_TEXNAME tutomsg_big_textures[33] = {
    {TEXT_121, 0, 0}, {TEXT_122, 0, 0}, {TEXT_123, 0, 0}, {TEXT_124, 0, 0},
    {TEXT_125, 0, 0}, {TEXT_126, 0, 0}, {TEXT_127, 0, 0}, {TEXT_128, 0, 0},
    {TEXT_129, 0, 0}, {TEXT_130, 0, 0}, {TEXT_131, 0, 0}, {TEXT_132, 0, 0},
    {TEXT_133, 0, 0}, {TEXT_134, 0, 0}, {TEXT_135, 0, 0}, {TEXT_136, 0, 0},
    {TEXT_137, 0, 0}, {TEXT_138, 0, 0}, {TEXT_139, 0, 0}, {TEXT_140, 0, 0},
    {TEXT_141, 0, 0}, {TEXT_142, 0, 0}, {TEXT_143, 0, 0}, {TEXT_144, 0, 0},
    {TEXT_145, 0, 0}, {TEXT_146, 0, 0}, {TEXT_147, 0, 0}, {TEXT_148, 0, 0},
    {TEXT_149, 0, 0}, {TEXT_150, 0, 0}, {TEXT_151, 0, 0}, {TEXT_152, 0, 0},
    {TEXT_153, 0, 0},
};
#else
static NJS_TEXNAME tutomsg_big_textures[34] = {
    {TEXT_124, 0, 0}, {TEXT_125, 0, 0}, {TEXT_126, 0, 0}, {TEXT_127, 0, 0},
    {TEXT_128, 0, 0}, {TEXT_129, 0, 0}, {TEXT_130, 0, 0}, {TEXT_131, 0, 0},
    {TEXT_132, 0, 0}, {TEXT_133, 0, 0}, {TEXT_134, 0, 0}, {TEXT_135, 0, 0},
    {TEXT_136, 0, 0}, {TEXT_137, 0, 0}, {TEXT_138, 0, 0}, {TEXT_139, 0, 0},
    {TEXT_140, 0, 0}, {TEXT_141, 0, 0}, {TEXT_142, 0, 0}, {TEXT_143, 0, 0},
    {TEXT_144, 0, 0}, {TEXT_145, 0, 0}, {TEXT_146, 0, 0}, {TEXT_147, 0, 0},
    {TEXT_148, 0, 0}, {TEXT_149, 0, 0}, {TEXT_150, 0, 0}, {TEXT_151, 0, 0},
    {TEXT_152, 0, 0}, {TEXT_153, 0, 0}, {TEXT_154, 0, 0}, {TEXT_155, 0, 0},
    {TEXT_156, 0, 0}, {TEXT_157, 0, 0},
};
#endif
static NJS_TEXLIST tutomsg_big_texlist = {
#include "summary/tutorial/tutomsg_big_texlist.inc"
};
#if REGION <= REGION_JAPAN
/* each character's own texlist, by story. nothing reads them */
static NJS_TEXLIST *tutorial_texlists[TUTORIALS] = {
    &tutomsg_sonic_texlist, &tutomsg_tails_texlist, &tutomsg_knuckles_texlist,
    &tutomsg_amy_texlist,   &tutomsg_big_texlist,   &tutomsg_e102_texlist,
};
/* clang-format off */
static Sint16 sonic_layout_0[] = {
    5,
    0, 0, 8,
    1, 136, 0,
    2, 136, 24,
    3, 136, 64,
    4, 136, 96,
};
static Sint16 sonic_layout_1[] = {
    4,
    5, 0, 0,
    6, 0, 32,
    7, 0, 64,
    8, 0, 96,
};
static Sint16 sonic_layout_2[] = {
    5,
    9, 0, 0,
    10, 0, 32,
    11, 0, 64,
    12, 0, 96,
    13, 0, 128,
};
static Sint16 sonic_layout_3[] = {
    5,
    14, 0, 0,
    15, 0, 32,
    16, 0, 64,
    17, 0, 96,
    18, 0, 128,
};
static Sint16 sonic_layout_4[] = {
    5,
    19, 0, 0,
    20, 0, 32,
    21, 0, 64,
    22, 0, 96,
    23, 0, 128,
};
static Sint16 sonic_layout_5[] = {
    3,
    24, 0, 0,
    25, 0, 32,
    26, 0, 64,
};
static Sint16 sonic_layout_6[] = {
    2,
    27, 0, 0,
    28, 0, 32,
};
/* clang-format on */
static struct tutorial_page sonic_pages[7] = {
    {PAGE_ALWAYS, 400, 144, 0, {NULL, (struct screen_parts *)sonic_layout_0}},
    {PAGE_ALWAYS, 400, 128, 0, {NULL, (struct screen_parts *)sonic_layout_1}},
    {141, 400, 160, 0, {NULL, (struct screen_parts *)sonic_layout_2}},
    {142, 400, 160, 0, {NULL, (struct screen_parts *)sonic_layout_3}},
    {PAGE_ALWAYS, 400, 160, 0, {NULL, (struct screen_parts *)sonic_layout_4}},
    {PAGE_ALWAYS, 400, 96, 0, {NULL, (struct screen_parts *)sonic_layout_5}},
    {PAGE_ALWAYS, 400, 64, 0, {NULL, (struct screen_parts *)sonic_layout_6}},
};
/* clang-format off */
static Sint16 tails_layout_0[] = {
    4,
    0, 0, 8,
    1, 136, 0,
    2, 136, 24,
    4, 136, 96,
};
static Sint16 tails_layout_1[] = {
    1,
    2, 136, 64,
};
static Sint16 tails_layout_2[] = {
    2,
    6, 0, 32,
    7, 0, 64,
};
static Sint16 tails_layout_3[] = {
    4,
    4, 0, 0,
    5, 0, 96,
    6, 0, 128,
    7, 0, 160,
};
static Sint16 tails_layout_4[] = {
    2,
    8, 0, 0,
    9, 0, 32,
};
static Sint16 tails_layout_5[] = {
    1,
    10, 0, 32,
};
static Sint16 tails_layout_6[] = {
    3,
    10, 0, 0,
    11, 0, 64,
    12, 0, 96,
};
static Sint16 tails_layout_7[] = {
    1,
    24, 0, 0,
};
static Sint16 tails_layout_8[] = {
    2,
    13, 0, 32,
    14, 0, 64,
};
static Sint16 tails_layout_9[] = {
    2,
    15, 0, 0,
    16, 0, 32,
};
/* clang-format on */
static struct tutorial_page tails_pages[8] = {
    {PAGE_ALWAYS,
     400,
     144,
     0,
     {(struct screen_parts *)tails_layout_0,
      (struct screen_parts *)tails_layout_1}},
    {PAGE_ALWAYS,
     400,
     192,
     0,
     {(struct screen_parts *)tails_layout_2,
      (struct screen_parts *)tails_layout_3}},
    {PAGE_ALWAYS, 400, 64, 0, {NULL, (struct screen_parts *)tails_layout_4}},
    {219,
     400,
     128,
     0,
     {(struct screen_parts *)tails_layout_5,
      (struct screen_parts *)tails_layout_6}},
    {PAGE_ALWAYS, 400, 160, 0, {(struct screen_parts *)sonic_layout_4, NULL}},
    {PAGE_ALWAYS,
     400,
     96,
     0,
     {(struct screen_parts *)tails_layout_7,
      (struct screen_parts *)tails_layout_8}},
    {PAGE_ALWAYS, 400, 64, 0, {NULL, (struct screen_parts *)tails_layout_9}},
    {PAGE_ALWAYS, 400, 64, 0, {(struct screen_parts *)sonic_layout_6, NULL}},
};
/* clang-format off */
static Sint16 knuckles_layout_0[] = {
    1,
    1, 136, 64,
};
static Sint16 knuckles_layout_1[] = {
    1,
    6, 0, 32,
};
static Sint16 knuckles_layout_2[] = {
    4,
    2, 0, 0,
    26, 0, 64,
    4, 0, 96,
    5, 0, 128,
};
static Sint16 knuckles_layout_3[] = {
    4,
    6, 0, 0,
    7, 0, 32,
    8, 0, 64,
    9, 0, 96,
};
static Sint16 knuckles_layout_4[] = {
    4,
    10, 0, 0,
    11, 0, 32,
    12, 0, 64,
    13, 0, 96,
};
static Sint16 knuckles_layout_5[] = {
    2,
    10, 0, 32,
    11, 0, 64,
};
static Sint16 knuckles_layout_6[] = {
    3,
    14, 0, 0,
    15, 0, 96,
    16, 0, 128,
};
static Sint16 knuckles_layout_7[] = {
    1,
    24, 0, 0,
};
static Sint16 knuckles_layout_8[] = {
    2,
    17, 0, 32,
    18, 0, 64,
};
static Sint16 knuckles_layout_9[] = {
    6,
    19, 0, 0,
    20, 0, 32,
    21, 0, 64,
    22, 0, 128,
    23, 320, 128,
    0, 64, 120,
};
static Sint16 knuckles_layout_10[] = {
    2,
    24, 0, 0,
    25, 0, 32,
};
/* clang-format on */
static struct tutorial_page knuckles_pages[9] = {
    {PAGE_ALWAYS,
     400,
     144,
     0,
     {(struct screen_parts *)tails_layout_0,
      (struct screen_parts *)knuckles_layout_0}},
    {PAGE_ALWAYS,
     400,
     160,
     0,
     {(struct screen_parts *)knuckles_layout_1,
      (struct screen_parts *)knuckles_layout_2}},
    {PAGE_ALWAYS,
     400,
     128,
     0,
     {NULL, (struct screen_parts *)knuckles_layout_3}},
    {281, 400, 128, 0, {NULL, (struct screen_parts *)knuckles_layout_4}},
    {282,
     400,
     160,
     0,
     {(struct screen_parts *)knuckles_layout_5,
      (struct screen_parts *)knuckles_layout_6}},
    {PAGE_ALWAYS, 400, 160, 0, {(struct screen_parts *)sonic_layout_4, NULL}},
    {PAGE_ALWAYS,
     400,
     96,
     0,
     {(struct screen_parts *)knuckles_layout_7,
      (struct screen_parts *)knuckles_layout_8}},
    {PAGE_ALWAYS,
     400,
     192,
     0,
     {NULL, (struct screen_parts *)knuckles_layout_9}},
    {PAGE_ALWAYS,
     400,
     64,
     0,
     {NULL, (struct screen_parts *)knuckles_layout_10}},
};
/* clang-format off */
static Sint16 amy_layout_0[] = {
    3,
    0, 0, 8,
    1, 136, 0,
    2, 136, 24,
};
static Sint16 amy_layout_1[] = {
    2,
    0, 136, 64,
    1, 136, 96,
};
static Sint16 amy_layout_2[] = {
    4,
    2, 0, 0,
    3, 0, 32,
    4, 0, 64,
    5, 0, 96,
};
static Sint16 amy_layout_3[] = {
    4,
    6, 0, 0,
    7, 0, 32,
    8, 0, 64,
    9, 0, 96,
};
static Sint16 amy_layout_4[] = {
    4,
    10, 0, 0,
    11, 0, 32,
    12, 0, 64,
    13, 0, 96,
};
static Sint16 amy_layout_5[] = {
    1,
    24, 0, 0,
};
static Sint16 amy_layout_6[] = {
    2,
    15, 0, 32,
    16, 0, 64,
};
static Sint16 amy_layout_7[] = {
    3,
    17, 0, 0,
    18, 0, 32,
    19, 0, 64,
};
/* clang-format on */
static struct tutorial_page amy_pages[7] = {
    {PAGE_ALWAYS,
     400,
     144,
     0,
     {(struct screen_parts *)amy_layout_0,
      (struct screen_parts *)amy_layout_1}},
    {PAGE_ALWAYS, 400, 128, 0, {NULL, (struct screen_parts *)amy_layout_2}},
    {PAGE_ALWAYS, 400, 128, 0, {NULL, (struct screen_parts *)amy_layout_3}},
    {338, 400, 128, 0, {NULL, (struct screen_parts *)amy_layout_4}},
    {PAGE_ALWAYS, 400, 160, 0, {(struct screen_parts *)sonic_layout_4, NULL}},
    {PAGE_ALWAYS,
     400,
     96,
     0,
     {(struct screen_parts *)amy_layout_5,
      (struct screen_parts *)amy_layout_6}},
    {PAGE_ALWAYS, 400, 96, 0, {NULL, (struct screen_parts *)amy_layout_7}},
};
/* clang-format off */
static Sint16 e102_layout_0[] = {
    2,
    2, 136, 64,
    3, 136, 96,
};
static Sint16 e102_layout_1[] = {
    1,
    10, 0, 32,
};
static Sint16 e102_layout_2[] = {
    6,
    4, 0, 0,
    5, 0, 64,
    6, 0, 96,
    7, 0, 128,
    8, 0, 160,
    9, 0, 192,
};
static Sint16 e102_layout_3[] = {
    4,
    10, 0, 0,
    11, 0, 32,
    12, 0, 64,
    13, 0, 96,
};
static Sint16 e102_layout_4[] = {
    5,
    14, 0, 0,
    15, 0, 32,
    16, 0, 64,
    17, 0, 96,
    18, 0, 128,
};
static Sint16 e102_layout_5[] = {
    1,
    24, 0, 0,
};
static Sint16 e102_layout_6[] = {
    2,
    19, 0, 32,
    20, 0, 64,
};
static Sint16 e102_layout_7[] = {
    3,
    21, 0, 0,
    22, 0, 32,
    0, 288, 64,
};
static Sint16 e102_layout_8[] = {
    3,
    23, 0, 0,
    24, 0, 32,
    1, 96, 64,
};
/* clang-format on */
static struct tutorial_page e102_pages[8] = {
    {PAGE_ALWAYS,
     400,
     144,
     0,
     {(struct screen_parts *)amy_layout_0,
      (struct screen_parts *)e102_layout_0}},
    {PAGE_ALWAYS,
     400,
     224,
     0,
     {(struct screen_parts *)e102_layout_1,
      (struct screen_parts *)e102_layout_2}},
    {PAGE_ALWAYS, 400, 128, 0, {NULL, (struct screen_parts *)e102_layout_3}},
    {393, 400, 160, 0, {NULL, (struct screen_parts *)e102_layout_4}},
    {PAGE_ALWAYS, 400, 160, 0, {(struct screen_parts *)sonic_layout_4, NULL}},
    {PAGE_ALWAYS,
     400,
     96,
     0,
     {(struct screen_parts *)e102_layout_5,
      (struct screen_parts *)e102_layout_6}},
    {PAGE_ALWAYS, 400, 128, 0, {NULL, (struct screen_parts *)e102_layout_7}},
    {PAGE_ALWAYS, 400, 128, 0, {NULL, (struct screen_parts *)e102_layout_8}},
};
/* clang-format off */
static Sint16 big_layout_0[] = {
    1,
    2, 136, 64,
};
static Sint16 big_layout_1[] = {
    1,
    10, 0, 32,
};
static Sint16 big_layout_2[] = {
    5,
    4, 0, 0,
    5, 0, 64,
    6, 0, 96,
    7, 0, 128,
    8, 0, 160,
};
static Sint16 big_layout_3[] = {
    1,
    10, 0, 32,
};
static Sint16 big_layout_4[] = {
    3,
    9, 0, 0,
    10, 0, 64,
    11, 0, 96,
};
static Sint16 big_layout_5[] = {
    3,
    12, 0, 0,
    13, 0, 32,
    14, 0, 64,
};
static Sint16 big_layout_6[] = {
    5,
    15, 0, 0,
    16, 0, 32,
    17, 0, 64,
    18, 0, 96,
    32, 0, 128,
};
static Sint16 big_layout_7[] = {
    1,
    19, 0, 160,
};
static Sint16 big_layout_8[] = {
    2,
    20, 0, 32,
    21, 0, 64,
};
static Sint16 big_layout_9[] = {
    2,
    22, 0, 0,
    23, 0, 32,
};
static Sint16 big_layout_10[] = {
    3,
    24, 0, 0,
    25, 0, 32,
    26, 0, 64,
};
static Sint16 big_layout_11[] = {
    6,
    27, 0, 0,
    28, 0, 32,
    29, 0, 64,
    30, 0, 96,
    31, 0, 128,
    0, 304, 0,
};
/* clang-format on */
static struct tutorial_page big_pages[10] = {
    {PAGE_ALWAYS,
     400,
     144,
     0,
     {(struct screen_parts *)tails_layout_0,
      (struct screen_parts *)big_layout_0}},
    {PAGE_ALWAYS,
     400,
     192,
     0,
     {(struct screen_parts *)big_layout_1,
      (struct screen_parts *)big_layout_2}},
    {PAGE_ALWAYS,
     400,
     128,
     0,
     {(struct screen_parts *)big_layout_3,
      (struct screen_parts *)big_layout_4}},
    {464, 400, 96, 0, {NULL, (struct screen_parts *)big_layout_5}},
    {PAGE_ALWAYS, 400, 160, 0, {NULL, (struct screen_parts *)big_layout_6}},
    {PAGE_ALWAYS,
     400,
     192,
     0,
     {(struct screen_parts *)sonic_layout_4,
      (struct screen_parts *)big_layout_7}},
    {PAGE_ALWAYS,
     400,
     96,
     0,
     {(struct screen_parts *)tails_layout_7,
      (struct screen_parts *)big_layout_8}},
    {PAGE_ALWAYS, 400, 64, 0, {NULL, (struct screen_parts *)big_layout_9}},
    {PAGE_ALWAYS, 400, 96, 0, {NULL, (struct screen_parts *)big_layout_10}},
    {PAGE_ALWAYS, 400, 208, 0, {NULL, (struct screen_parts *)big_layout_11}},
};
static struct tutorial tutorials[TUTORIALS] = {
    {7,
     5,
     sonic_pages,
     {NULL, &tutomsg_sonic_texlist},
     {NULL, "tutomsg_sonic"}},
    {8,
     5,
     tails_pages,
     {&tutomsg_sonic_texlist, &tutomsg_tails_texlist},
     {"tutomsg_sonic", "tutomsg_tails"}},
    {9,
     6,
     knuckles_pages,
     {&tutomsg_sonic_texlist, &tutomsg_knuckles_texlist},
     {"tutomsg_sonic", "tutomsg_knuckles"}},
    {7,
     5,
     amy_pages,
     {&tutomsg_sonic_texlist, &tutomsg_amy_texlist},
     {"tutomsg_sonic", "tutomsg_amy"}},
    {10,
     6,
     big_pages,
     {&tutomsg_sonic_texlist, &tutomsg_big_texlist},
     {"tutomsg_sonic", "tutomsg_big"}},
    {8,
     5,
     e102_pages,
     {&tutomsg_sonic_texlist, &tutomsg_e102_texlist},
     {"tutomsg_sonic", "tutomsg_e102"}},
};
#else
/* Sonic's pictures, each a count of parts and the parts, as
 * struct screen_parts lays them out */
static Sint16 sonic_layout_0[16] = {
#include "summary/tutorial/sonic_layout_0.inc"
};
static Sint16 sonic_layout_1[13] = {
#include "summary/tutorial/sonic_layout_1.inc"
};
static Sint16 sonic_layout_2[16] = {
#include "summary/tutorial/sonic_layout_2.inc"
};
static Sint16 sonic_layout_3[16] = {
#include "summary/tutorial/sonic_layout_3.inc"
};
static Sint16 sonic_layout_4[19] = {
#include "summary/tutorial/sonic_layout_4.inc"
};
static Sint16 sonic_layout_5[10] = {
#include "summary/tutorial/sonic_layout_5.inc"
};
static Sint16 sonic_layout_6[7] = {
#include "summary/tutorial/sonic_layout_6.inc"
};
static struct tutorial_page japanese_sonic_pages[7] = {
#include "summary/tutorial/japanese_sonic_pages.inc"
};
static struct tutorial_page english_sonic_pages[7] = {
#include "summary/tutorial/english_sonic_pages.inc"
};
static struct tutorial_page french_sonic_pages[7] = {
#include "summary/tutorial/french_sonic_pages.inc"
};
static struct tutorial_page spanish_sonic_pages[7] = {
#include "summary/tutorial/spanish_sonic_pages.inc"
};
static struct tutorial_page german_sonic_pages[7] = {
#include "summary/tutorial/german_sonic_pages.inc"
};
/* Tails's pictures, each a count of parts and the parts, as
 * struct screen_parts lays them out */
static Sint16 tails_layout_0[13] = {
#include "summary/tutorial/tails_layout_0.inc"
};
static Sint16 tails_layout_1[4] = {
#include "summary/tutorial/tails_layout_1.inc"
};
static Sint16 tails_layout_2[7] = {
#include "summary/tutorial/tails_layout_2.inc"
};
static Sint16 tails_layout_3[13] = {
#include "summary/tutorial/tails_layout_3.inc"
};
static Sint16 tails_layout_4[19] = {
#include "summary/tutorial/tails_layout_4.inc"
};
static Sint16 tails_layout_5[7] = {
#include "summary/tutorial/tails_layout_5.inc"
};
static Sint16 tails_layout_6[4] = {
#include "summary/tutorial/tails_layout_6.inc"
};
static Sint16 tails_layout_7[10] = {
#include "summary/tutorial/tails_layout_7.inc"
};
static Sint16 tails_layout_8[10] = {
#include "summary/tutorial/tails_layout_8.inc"
};
static Sint16 tails_layout_9[4] = {
#include "summary/tutorial/tails_layout_9.inc"
};
static Sint16 tails_layout_10[7] = {
#include "summary/tutorial/tails_layout_10.inc"
};
static Sint16 tails_layout_11[7] = {
#include "summary/tutorial/tails_layout_11.inc"
};
static struct tutorial_page japanese_tails_pages[8] = {
#include "summary/tutorial/japanese_tails_pages.inc"
};
static struct tutorial_page english_tails_pages[7] = {
#include "summary/tutorial/english_tails_pages.inc"
};
static struct tutorial_page french_tails_pages[7] = {
#include "summary/tutorial/french_tails_pages.inc"
};
static struct tutorial_page spanish_tails_pages[7] = {
#include "summary/tutorial/spanish_tails_pages.inc"
};
static struct tutorial_page german_tails_pages[7] = {
#include "summary/tutorial/german_tails_pages.inc"
};
/* Knuckles's pictures, each a count of parts and the parts, as
 * struct screen_parts lays them out */
static Sint16 knuckles_layout_0[4] = {
#include "summary/tutorial/knuckles_layout_0.inc"
};
static Sint16 knuckles_layout_1[7] = {
#include "summary/tutorial/knuckles_layout_1.inc"
};
static Sint16 knuckles_layout_2[10] = {
#include "summary/tutorial/knuckles_layout_2.inc"
};
static Sint16 knuckles_layout_3[16] = {
#include "summary/tutorial/knuckles_layout_3.inc"
};
static Sint16 knuckles_layout_4[13] = {
#include "summary/tutorial/knuckles_layout_4.inc"
};
static Sint16 knuckles_layout_5[13] = {
#include "summary/tutorial/knuckles_layout_5.inc"
};
static Sint16 knuckles_layout_6[4] = {
#include "summary/tutorial/knuckles_layout_6.inc"
};
static Sint16 knuckles_layout_7[10] = {
#include "summary/tutorial/knuckles_layout_7.inc"
};
static Sint16 knuckles_layout_8[4] = {
#include "summary/tutorial/knuckles_layout_8.inc"
};
static Sint16 knuckles_layout_9[7] = {
#include "summary/tutorial/knuckles_layout_9.inc"
};
static Sint16 knuckles_layout_10[19] = {
#include "summary/tutorial/knuckles_layout_10.inc"
};
static Sint16 knuckles_layout_11[7] = {
#include "summary/tutorial/knuckles_layout_11.inc"
};
static struct tutorial_page japanese_knuckles_pages[9] = {
#include "summary/tutorial/japanese_knuckles_pages.inc"
};
static struct tutorial_page english_knuckles_pages[8] = {
#include "summary/tutorial/english_knuckles_pages.inc"
};
static struct tutorial_page french_knuckles_pages[8] = {
#include "summary/tutorial/french_knuckles_pages.inc"
};
static struct tutorial_page spanish_knuckles_pages[8] = {
#include "summary/tutorial/spanish_knuckles_pages.inc"
};
static struct tutorial_page german_knuckles_pages[8] = {
#include "summary/tutorial/german_knuckles_pages.inc"
};
/* Amy's pictures, each a count of parts and the parts, as
 * struct screen_parts lays them out */
static Sint16 amy_layout_0[10] = {
#include "summary/tutorial/amy_layout_0.inc"
};
static Sint16 amy_layout_1[7] = {
#include "summary/tutorial/amy_layout_1.inc"
};
static Sint16 amy_layout_2[13] = {
#include "summary/tutorial/amy_layout_2.inc"
};
static Sint16 amy_layout_3[13] = {
#include "summary/tutorial/amy_layout_3.inc"
};
static Sint16 amy_layout_4[13] = {
#include "summary/tutorial/amy_layout_4.inc"
};
static Sint16 amy_layout_5[4] = {
#include "summary/tutorial/amy_layout_5.inc"
};
static Sint16 amy_layout_6[7] = {
#include "summary/tutorial/amy_layout_6.inc"
};
static Sint16 amy_layout_7[10] = {
#include "summary/tutorial/amy_layout_7.inc"
};
static struct tutorial_page japanese_amy_pages[7] = {
#include "summary/tutorial/japanese_amy_pages.inc"
};
static struct tutorial_page english_amy_pages[7] = {
#include "summary/tutorial/english_amy_pages.inc"
};
static struct tutorial_page french_amy_pages[7] = {
#include "summary/tutorial/french_amy_pages.inc"
};
static struct tutorial_page spanish_amy_pages[7] = {
#include "summary/tutorial/spanish_amy_pages.inc"
};
static struct tutorial_page german_amy_pages[7] = {
#include "summary/tutorial/german_amy_pages.inc"
};
/* Gamma's pictures, each a count of parts and the parts, as
 * struct screen_parts lays them out */
static Sint16 e102_layout_0[7] = {
#include "summary/tutorial/e102_layout_0.inc"
};
static Sint16 e102_layout_1[4] = {
#include "summary/tutorial/e102_layout_1.inc"
};
static Sint16 e102_layout_2[19] = {
#include "summary/tutorial/e102_layout_2.inc"
};
static Sint16 e102_layout_3[13] = {
#include "summary/tutorial/e102_layout_3.inc"
};
static Sint16 e102_layout_4[16] = {
#include "summary/tutorial/e102_layout_4.inc"
};
static Sint16 e102_layout_5[4] = {
#include "summary/tutorial/e102_layout_5.inc"
};
static Sint16 e102_layout_6[7] = {
#include "summary/tutorial/e102_layout_6.inc"
};
static Sint16 e102_layout_7[10] = {
#include "summary/tutorial/e102_layout_7.inc"
};
static Sint16 e102_layout_8[10] = {
#include "summary/tutorial/e102_layout_8.inc"
};
static struct tutorial_page japanese_e102_pages[8] = {
#include "summary/tutorial/japanese_e102_pages.inc"
};
static struct tutorial_page english_e102_pages[8] = {
#include "summary/tutorial/english_e102_pages.inc"
};
static struct tutorial_page french_e102_pages[8] = {
#include "summary/tutorial/french_e102_pages.inc"
};
static struct tutorial_page spanish_e102_pages[8] = {
#include "summary/tutorial/spanish_e102_pages.inc"
};
static struct tutorial_page german_e102_pages[8] = {
#include "summary/tutorial/german_e102_pages.inc"
};
/* Big's pictures, each a count of parts and the parts, as
 * struct screen_parts lays them out */
static Sint16 big_layout_0[10] = {
#include "summary/tutorial/big_layout_0.inc"
};
static Sint16 big_layout_1[4] = {
#include "summary/tutorial/big_layout_1.inc"
};
static Sint16 big_layout_2[7] = {
#include "summary/tutorial/big_layout_2.inc"
};
static Sint16 big_layout_3[4] = {
#include "summary/tutorial/big_layout_3.inc"
};
static Sint16 big_layout_4[16] = {
#include "summary/tutorial/big_layout_4.inc"
};
static Sint16 big_layout_5[4] = {
#include "summary/tutorial/big_layout_5.inc"
};
static Sint16 big_layout_6[10] = {
#include "summary/tutorial/big_layout_6.inc"
};
static Sint16 big_layout_7[13] = {
#include "summary/tutorial/big_layout_7.inc"
};
static Sint16 big_layout_8[16] = {
#include "summary/tutorial/big_layout_8.inc"
};
static Sint16 big_layout_9[16] = {
#include "summary/tutorial/big_layout_9.inc"
};
static Sint16 big_layout_10[4] = {
#include "summary/tutorial/big_layout_10.inc"
};
static Sint16 big_layout_11[7] = {
#include "summary/tutorial/big_layout_11.inc"
};
static Sint16 big_layout_12[7] = {
#include "summary/tutorial/big_layout_12.inc"
};
static Sint16 big_layout_13[10] = {
#include "summary/tutorial/big_layout_13.inc"
};
static Sint16 big_layout_14[19] = {
#include "summary/tutorial/big_layout_14.inc"
};
static Sint16 big_layout_15[19] = {
#include "summary/tutorial/big_layout_15.inc"
};
static Sint16 big_layout_16[19] = {
#include "summary/tutorial/big_layout_16.inc"
};
static Sint16 big_layout_17[19] = {
#include "summary/tutorial/big_layout_17.inc"
};
static Sint16 big_layout_18[19] = {
#include "summary/tutorial/big_layout_18.inc"
};
static struct tutorial_page japanese_big_pages[10] = {
#include "summary/tutorial/japanese_big_pages.inc"
};
static struct tutorial_page english_big_pages[9] = {
#include "summary/tutorial/english_big_pages.inc"
};
static struct tutorial_page french_big_pages[9] = {
#include "summary/tutorial/french_big_pages.inc"
};
static struct tutorial_page spanish_big_pages[9] = {
#include "summary/tutorial/spanish_big_pages.inc"
};
static struct tutorial_page german_big_pages[9] = {
#include "summary/tutorial/german_big_pages.inc"
};
static struct tutorial english_tutorials[TUTORIALS] = {
    {VALUE_1,
     VALUE_2,
     english_sonic_pages,
     {NULL, &tutomsg_sonic_texlist},
     {NULL, TEXT_158}},
    {VALUE_3,
     VALUE_4,
     english_tails_pages,
     {&tutomsg_sonic_texlist, &tutomsg_tails_texlist},
     {TEXT_158, TEXT_159}},
    {VALUE_5,
     VALUE_6,
     english_knuckles_pages,
     {&tutomsg_sonic_texlist, &tutomsg_knuckles_texlist},
     {TEXT_158, TEXT_160}},
    {VALUE_7,
     VALUE_8,
     english_amy_pages,
     {&tutomsg_sonic_texlist, &tutomsg_amy_texlist},
     {TEXT_158, TEXT_161}},
    {VALUE_9,
     VALUE_10,
     english_big_pages,
     {&tutomsg_sonic_texlist, &tutomsg_big_texlist},
     {TEXT_158, TEXT_162}},
    {VALUE_11,
     VALUE_12,
     english_e102_pages,
     {&tutomsg_sonic_texlist, &tutomsg_e102_texlist},
     {TEXT_158, TEXT_163}},
};
static struct tutorial japanese_tutorials[TUTORIALS] = {
    {VALUE_13,
     VALUE_14,
     japanese_sonic_pages,
     {NULL, &tutomsg_sonic_texlist},
     {NULL, TEXT_164}},
    {VALUE_15,
     VALUE_16,
     japanese_tails_pages,
     {&tutomsg_sonic_texlist, &tutomsg_tails_texlist},
     {TEXT_164, TEXT_165}},
    {VALUE_17,
     VALUE_18,
     japanese_knuckles_pages,
     {&tutomsg_sonic_texlist, &tutomsg_knuckles_texlist},
     {TEXT_164, TEXT_166}},
    {VALUE_19,
     VALUE_20,
     japanese_amy_pages,
     {&tutomsg_sonic_texlist, &tutomsg_amy_texlist},
     {TEXT_164, TEXT_167}},
    {VALUE_21,
     VALUE_22,
     japanese_big_pages,
     {&tutomsg_sonic_texlist, &tutomsg_big_texlist},
     {TEXT_164, TEXT_168}},
    {VALUE_23,
     VALUE_24,
     japanese_e102_pages,
     {&tutomsg_sonic_texlist, &tutomsg_e102_texlist},
     {TEXT_164, TEXT_169}},
};
static struct tutorial french_tutorials[TUTORIALS] = {
    {VALUE_25,
     VALUE_26,
     french_sonic_pages,
     {NULL, &tutomsg_sonic_texlist},
     {NULL, TEXT_170}},
    {VALUE_27,
     VALUE_28,
     french_tails_pages,
     {&tutomsg_sonic_texlist, &tutomsg_tails_texlist},
     {TEXT_170, TEXT_171}},
    {VALUE_29,
     VALUE_30,
     french_knuckles_pages,
     {&tutomsg_sonic_texlist, &tutomsg_knuckles_texlist},
     {TEXT_170, TEXT_172}},
    {VALUE_31,
     VALUE_32,
     french_amy_pages,
     {&tutomsg_sonic_texlist, &tutomsg_amy_texlist},
     {TEXT_170, TEXT_173}},
    {VALUE_33,
     VALUE_34,
     french_big_pages,
     {&tutomsg_sonic_texlist, &tutomsg_big_texlist},
     {TEXT_170, TEXT_174}},
    {VALUE_35,
     VALUE_36,
     french_e102_pages,
     {&tutomsg_sonic_texlist, &tutomsg_e102_texlist},
     {TEXT_170, TEXT_175}},
};
static struct tutorial german_tutorials[TUTORIALS] = {
    {VALUE_37,
     VALUE_38,
     german_sonic_pages,
     {NULL, &tutomsg_sonic_texlist},
     {NULL, TEXT_176}},
    {VALUE_39,
     VALUE_40,
     german_tails_pages,
     {&tutomsg_sonic_texlist, &tutomsg_tails_texlist},
     {TEXT_176, TEXT_177}},
    {VALUE_41,
     VALUE_42,
     german_knuckles_pages,
     {&tutomsg_sonic_texlist, &tutomsg_knuckles_texlist},
     {TEXT_176, TEXT_178}},
    {VALUE_43,
     VALUE_44,
     german_amy_pages,
     {&tutomsg_sonic_texlist, &tutomsg_amy_texlist},
     {TEXT_176, TEXT_179}},
    {VALUE_45,
     VALUE_46,
     german_big_pages,
     {&tutomsg_sonic_texlist, &tutomsg_big_texlist},
     {TEXT_176, TEXT_180}},
    {VALUE_47,
     VALUE_48,
     german_e102_pages,
     {&tutomsg_sonic_texlist, &tutomsg_e102_texlist},
     {TEXT_176, TEXT_181}},
};
static struct tutorial spanish_tutorials[TUTORIALS] = {
    {VALUE_49,
     VALUE_50,
     spanish_sonic_pages,
     {NULL, &tutomsg_sonic_texlist},
     {NULL, TEXT_182}},
    {VALUE_51,
     VALUE_52,
     spanish_tails_pages,
     {&tutomsg_sonic_texlist, &tutomsg_tails_texlist},
     {TEXT_182, TEXT_183}},
    {VALUE_53,
     VALUE_54,
     spanish_knuckles_pages,
     {&tutomsg_sonic_texlist, &tutomsg_knuckles_texlist},
     {TEXT_182, TEXT_184}},
    {VALUE_55,
     VALUE_56,
     spanish_amy_pages,
     {&tutomsg_sonic_texlist, &tutomsg_amy_texlist},
     {TEXT_182, TEXT_185}},
    {VALUE_57,
     VALUE_58,
     spanish_big_pages,
     {&tutomsg_sonic_texlist, &tutomsg_big_texlist},
     {TEXT_182, TEXT_186}},
    {VALUE_59,
     VALUE_60,
     spanish_e102_pages,
     {&tutomsg_sonic_texlist, &tutomsg_e102_texlist},
     {TEXT_182, TEXT_187}},
};
/* each text_language's tutorials, by story */
static struct tutorial *tutorial_languages[TEXT_LANGUAGES] = {
    japanese_tutorials, english_tutorials, french_tutorials,
    spanish_tutorials,  german_tutorials,
};
#endif

static void tutorial_draw(struct task *task);
static void tutorial_step(struct task *task);
/* @hack spelling: tutorial_step's call to tutorial_controls expands inline
 * (0x8c9018da to 0x8c9018e0). SHC still writes tutorial_controls' body,
 * since it has external linkage. as a call, 80 of tutorial_step's 80 words
 * differ */
#pragma inline(tutorial_controls)

void tutorial_load_textures(int story)
{
    char *files[2];
    NJS_TEXLIST *texlists[2];
    int i;
#if REGION > REGION_JAPAN
    struct tutorial *tutorials;
#endif

    for (i = 0; i < 2; i++) {
#if REGION > REGION_JAPAN
        tutorials = tutorial_languages[text_language];
#endif
        files[i] = tutorials[story].files[i];
        texlists[i] = tutorials[story].texlists[i];
        if (files[i] && texlists[i]) {
            texture_load_pvm(files[i], texlists[i]);
        }
    }
}

void tutorial_release_textures(int story)
{
    char *files[2];
    NJS_TEXLIST *texlists[2];
    int i;
#if REGION > REGION_JAPAN
    struct tutorial *tutorials;
#endif

    for (i = 0; i < 2; i++) {
#if REGION > REGION_JAPAN
        tutorials = tutorial_languages[text_language];
#endif
        files[i] = tutorials[story].files[i];
        texlists[i] = tutorials[story].texlists[i];
        if (files[i] && texlists[i]) {
            njReleaseTexture(texlists[i]);
        }
    }
}

void tutorial_parts_draw(struct screen_parts *picture, int unused, Float x,
                         Float y, Float z, Float scale_x, Float scale_y)
{
    struct screen_part *part = picture->parts;
    int i;
    Float part_x;
    Float part_y;

    for (i = 0; i < picture->count; i++) {
        part_x = (part->x * scale_x) + x;
        part_y = y + (part->y * scale_y);
        screen_quad_draw_scaled(part->texture, part_x, part_y, z, scale_x,
                                scale_y);
        part++;
    }
}

#if REGION <= REGION_JAPAN
static void tutorial_draw(struct task *task)
{
    struct task_work *work = task->work;
    struct tutorial_pager *pager = task->extra;
    struct tutorial *tutorial = TUTORIAL(work);
    struct tutorial_page *page;
    NJS_TEXLIST *texlist;
    struct screen_parts *parts;
    int i;

    njTextureFilterMode(NJD_TEXTUREFILTER_BILINEAR);
    page = &tutorial->pages[pager->page];
    for (i = 0; i < 2; i++) {
        texlist = tutorial->texlists[i];
        if (texlist) {
            njSetTexture(texlist);
            parts = page->parts[i];
            if (parts) {
                tutorial_parts_draw(parts, 0, work->pos.x, work->pos.y,
                                    work->pos.z - 10.0F, work->scl.x,
                                    work->scl.y);
            }
        }
    }
    screen_quad_colors(BOX_TOP, BOX_BOTTOM, BOX_TOP, BOX_BOTTOM);
    screen_box_draw(work->pos.x - 16.0F, work->pos.y - 16.0F, work->pos.z,
                    (page->width * work->scl.x) + 32.0F,
                    (page->height * work->scl.y) + 32.0F);
}
#else
static void tutorial_draw(struct task *task)
{
    struct task_work *work = task->work;
    struct tutorial_pager *pager = task->extra;
    struct tutorial *tutorial = TUTORIAL(work);
    struct tutorial_page *page;
    NJS_TEXLIST *texlist;
    struct screen_parts *parts;
    int i;
    NJS_POINT3 pos;

    njTextureFilterMode(NJD_TEXTUREFILTER_BILINEAR);
    /* @hack spelling: the page chosen inside the first read, index first;
     * gives US SUMMARY 0x8c901800's registers for pages and the texlists;
     * without it, 24 of 126 words differ */
    pos.x = (page = pager->page + tutorial->pages)->x;
    pos.y = page->y;
    pos.z = work->pos.z;
    for (i = 0; i < 2; i++) {
        texlist = tutorial->texlists[i];
        if (texlist) {
            njSetTexture(texlist);
            parts = page->parts[i];
            if (parts) {
                tutorial_parts_draw(parts, 0, pos.x, pos.y, pos.z - 10.0F,
                                    work->scl.x, work->scl.y);
            }
        }
    }
    screen_quad_colors(BOX_TOP, BOX_BOTTOM, BOX_TOP, BOX_BOTTOM);
    screen_box_draw(pos.x - 16.0F, pos.y - 16.0F, pos.z,
                    (page->width * work->scl.x) + 32.0F,
                    (page->height * work->scl.y) + 32.0F);
}
#endif

static void tutorial_step(struct task *task)
{
    struct task_work *work = task->work;
    struct tutorial_pager *pager = task->extra;
    Sint8 was_past;

    switch (work->mode) {
    case TUTORIAL_SHOWN:
        work->scl.y = 1.0F;
        work->scl.x = 1.0F;
        break;
    case TUTORIAL_TURN:
        work->scl.y -= pager->speed;
        if (work->scl.y <= 0.0F) {
            work->scl.y = 0.0F;
            work->mode = TUTORIAL_OPEN;
            pager->page = pager->next;
        }
        break;
    case TUTORIAL_OPEN:
        work->scl.y += pager->speed;
        if (work->scl.y >= 1.0F) {
            work->scl.y = 1.0F;
            work->mode = TUTORIAL_SHOWN;
        }
        break;
    }
    work->flags &= ~TUTORIAL_CROSSED;
    was_past = pager->past_controls;
    if (pager->page < tutorial_controls(task)) {
        pager->past_controls = 0;
    } else {
        pager->past_controls = 1;
    }
    if (was_past != pager->past_controls) {
        work->flags |= TUTORIAL_CROSSED;
    }
}

struct task *tutorial_create(int level, int story, NJS_POINT3 *pos)
{
    NJS_POINT3 at;
    struct task *task;
    struct tutorial_pager *pager;
#if REGION > REGION_JAPAN
    /* @hack redundant: temp, set to the language's tutorials and never
     * read. without it, tutorial.c's object no longer matches; count
     * unmeasured */
    /* NOLINTNEXTLINE(clang-diagnostic-unused-but-set-variable) */
    struct tutorial *temp;
#endif

    at = tutorial_pos;
    task = task_create(TASK_WORK, level, tutorial_step);
    if (task) {
        task->extra = heap_calloc(1, sizeof(struct tutorial_pager));
        pager = task->extra;
        if (pos) {
            task->work->pos = *pos;
        } else {
            task->work->pos = at;
        }
        task->work->scl.x = task->work->scl.y = 1.0F;
#if REGION <= REGION_JAPAN
        pager->tutorial = task->work->vars.p[2] = &tutorials[story];
#else
        temp = tutorial_languages[text_language];
        pager->tutorial = task->work->vars.p[2] =
            &tutorial_languages[text_language][story];
#endif
        pager->speed = 0.1F;
        pager->past_controls = pager->unk_19 = 0;
        task->draw = tutorial_draw;
    }
    return task;
}

int tutorial_find_page(struct task *task, int direction)
{
    struct task_work *work = task->work;
    struct tutorial_pager *pager = task->extra;
    struct tutorial *tutorial;
    struct tutorial_page *page;
    int found;
    int next;

    pager->edge = work->id = TUTORIAL_INSIDE;
    tutorial = pager->tutorial;
    found = pager->page;
    switch (direction) {
    case 1:
        for (next = found + 1; next < tutorial->count; next++) {
            page = &tutorial->pages[next];
            /* @hack spelling: this loop's test of the page's flag, split into
             * an if and an else if that each break. with the other loop's
             * split, it keeps pager in R10 and event_flag_check's address in R9
             * (0x8c901a12 and 0x8c901a20); as a single test with ||, 52 of 92
             * words differ */
            if (page->flag == PAGE_ALWAYS) {
                break;
            } else if (event_flag_check(page->flag)) {
                break;
            }
        }
        if (next < tutorial->count) {
            found = next;
        } else {
            pager->edge = TUTORIAL_LAST;
        }
        break;
    case -1:
        for (next = found - 1; next >= 0; next--) {
            page = &tutorial->pages[next];
            /* @hack spelling: this loop's test of the page's flag, split into
             * an if and an else if that each break. with the other loop's
             * split, it keeps pager in R10 and event_flag_check's address in R9
             * (0x8c901a12 and 0x8c901a20); as a single test with ||, 34 of 92
             * words differ */
            if (page->flag == PAGE_ALWAYS) {
                break;
            } else if (event_flag_check(page->flag)) {
                break;
            }
        }
        if (next >= 0) {
            found = next;
        } else {
            pager->edge = TUTORIAL_FIRST;
        }
        break;
    }
    return found;
}

int tutorial_controls(struct task *task)
{
    struct tutorial *tutorial = TUTORIAL(task->work);

    return tutorial->controls;
}

int tutorial_get_page(struct task *task)
{
    struct tutorial_pager *pager = task->extra;

    return pager->page;
}

void tutorial_set_page(struct task *task, int page)
{
    struct tutorial_pager *pager = task->extra;

    pager->page = page;
}

void tutorial_set_next(struct task *task, int page)
{
    struct tutorial_pager *pager = task->extra;

    pager->next = page;
}

int tutorial_get_mode(struct task *task)
{
    return task->work->mode;
}

void tutorial_set_mode(struct task *task, int mode)
{
    task->work->mode = mode;
}

enum tutorial_edge tutorial_get_edge(struct task *task)
{
    struct tutorial_pager *pager = task->extra;

    return pager->edge;
}

void tutorial_turn(struct task *task, int page)
{
    struct tutorial_pager *pager = task->extra;

    task->work->mode = TUTORIAL_TURN;
    pager->next = page;
}
