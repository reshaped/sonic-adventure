/* math.src's vector and point math, angle lookups, color conversion and
 * memory fills, on SH4ZAM. make dc compiles this in place of
 * src/system/math.src. the dots, crosses, squared lengths, FSCAs, FSRRAs
 * and remainder are SH4ZAM's. angle_arc_tan2 rounds atan2f's angle, where
 * math.src interpolates a table */
#include <mathf.h>
#include <ninja.h>
#include <string.h>

#include "system/math.h"
#include "system/util.h"

/* math.h's macros that run these functions' helpers inline. this file
 * defines the functions from the helpers */
#undef vector_inner_product_across
#undef vector_magnitude_across
#undef vector_unit_across
#undef point_calc_xy

/* each table ends with 9, the NOP past its last entry that aligns the
 * image's code after it. a lookup of the last entry reads the NOP too, and
 * scales it by a fraction of 0. math.src keeps the tables in its code. here
 * each links after the image's other data */
/* the angle whose sine is n/256, for n from -256 to 256 */
LINKED_LAST_DATA(asin_table)
static const Sint16 asin_table[514] = {
    -16384, -15461, -15078, -14785, -14537, -14318, -14120, -13938, -13769,
    -13609, -13458, -13314, -13177, -13045, -12918, -12795, -12676, -12560,
    -12448, -12339, -12233, -12129, -12027, -11928, -11830, -11735, -11641,
    -11549, -11459, -11370, -11283, -11197, -11112, -11028, -10946, -10865,
    -10784, -10705, -10627, -10550, -10474, -10398, -10323, -10250, -10176,
    -10104, -10033, -9962,  -9891,  -9822,  -9753,  -9685,  -9617,  -9550,
    -9483,  -9417,  -9352,  -9287,  -9222,  -9158,  -9094,  -9031,  -8969,
    -8906,  -8845,  -8783,  -8722,  -8662,  -8601,  -8542,  -8482,  -8423,
    -8364,  -8306,  -8248,  -8190,  -8132,  -8075,  -8018,  -7962,  -7906,
    -7850,  -7794,  -7739,  -7683,  -7629,  -7574,  -7520,  -7465,  -7412,
    -7358,  -7305,  -7251,  -7198,  -7146,  -7093,  -7041,  -6989,  -6937,
    -6885,  -6834,  -6782,  -6731,  -6680,  -6630,  -6579,  -6529,  -6479,
    -6429,  -6379,  -6329,  -6280,  -6230,  -6181,  -6132,  -6083,  -6034,
    -5986,  -5937,  -5889,  -5841,  -5793,  -5745,  -5697,  -5650,  -5602,
    -5555,  -5507,  -5460,  -5413,  -5366,  -5320,  -5273,  -5227,  -5180,
    -5134,  -5088,  -5042,  -4996,  -4950,  -4904,  -4858,  -4813,  -4767,
    -4722,  -4677,  -4632,  -4587,  -4542,  -4497,  -4452,  -4407,  -4363,
    -4318,  -4274,  -4229,  -4185,  -4141,  -4096,  -4052,  -4008,  -3964,
    -3921,  -3877,  -3833,  -3790,  -3746,  -3703,  -3659,  -3616,  -3572,
    -3529,  -3486,  -3443,  -3400,  -3357,  -3314,  -3271,  -3228,  -3186,
    -3143,  -3100,  -3058,  -3015,  -2973,  -2930,  -2888,  -2846,  -2803,
    -2761,  -2719,  -2677,  -2635,  -2592,  -2550,  -2509,  -2467,  -2425,
    -2383,  -2341,  -2299,  -2258,  -2216,  -2174,  -2133,  -2091,  -2049,
    -2008,  -1966,  -1925,  -1883,  -1842,  -1801,  -1759,  -1718,  -1677,
    -1635,  -1594,  -1553,  -1512,  -1471,  -1430,  -1388,  -1347,  -1306,
    -1265,  -1224,  -1183,  -1142,  -1101,  -1060,  -1019,  -978,   -937,
    -896,   -856,   -815,   -774,   -733,   -692,   -651,   -611,   -570,
    -529,   -488,   -447,   -407,   -366,   -325,   -284,   -243,   -203,
    -162,   -121,   -80,    -40,    0,      41,     81,     122,    163,
    204,    244,    285,    326,    367,    408,    448,    489,    530,
    571,    612,    652,    693,    734,    775,    816,    857,    897,
    938,    979,    1020,   1061,   1102,   1143,   1184,   1225,   1266,
    1307,   1348,   1389,   1431,   1472,   1513,   1554,   1595,   1636,
    1678,   1719,   1760,   1802,   1843,   1884,   1926,   1967,   2009,
    2050,   2092,   2134,   2175,   2217,   2259,   2300,   2342,   2384,
    2426,   2468,   2510,   2551,   2593,   2636,   2678,   2720,   2762,
    2804,   2847,   2889,   2931,   2974,   3016,   3059,   3101,   3144,
    3187,   3229,   3272,   3315,   3358,   3401,   3444,   3487,   3530,
    3573,   3617,   3660,   3704,   3747,   3791,   3834,   3878,   3922,
    3965,   4009,   4053,   4097,   4142,   4186,   4230,   4275,   4319,
    4364,   4408,   4453,   4498,   4543,   4588,   4633,   4678,   4723,
    4768,   4814,   4859,   4905,   4951,   4997,   5043,   5089,   5135,
    5181,   5228,   5274,   5321,   5367,   5414,   5461,   5508,   5556,
    5603,   5651,   5698,   5746,   5794,   5842,   5890,   5938,   5987,
    6035,   6084,   6133,   6182,   6231,   6281,   6330,   6380,   6430,
    6480,   6530,   6580,   6631,   6681,   6732,   6783,   6835,   6886,
    6938,   6990,   7042,   7094,   7147,   7199,   7252,   7306,   7359,
    7413,   7466,   7521,   7575,   7630,   7684,   7740,   7795,   7851,
    7907,   7963,   8019,   8076,   8133,   8191,   8249,   8307,   8365,
    8424,   8483,   8543,   8602,   8663,   8723,   8784,   8846,   8907,
    8970,   9032,   9095,   9159,   9223,   9288,   9353,   9418,   9484,
    9551,   9618,   9686,   9754,   9823,   9892,   9963,   10034,  10105,
    10177,  10251,  10324,  10399,  10475,  10551,  10628,  10706,  10785,
    10866,  10947,  11029,  11113,  11198,  11284,  11371,  11460,  11550,
    11642,  11736,  11831,  11929,  12028,  12130,  12234,  12340,  12449,
    12561,  12677,  12796,  12919,  13046,  13178,  13315,  13459,  13610,
    13770,  13939,  14121,  14319,  14538,  14786,  15079,  15462,  16384,
    9,
};

/* the angle whose cosine is n/256, for n from -256 to 256. the first entry,
 * a half turn, is H'8000, which a Sint16 reads as -0x8000 */
LINKED_LAST_DATA(acos_table)
static const Sint16 acos_table[514] = {
    -32768, 31846, 31463, 31170, 30922, 30703, 30505, 30323, 30154, 29994,
    29843,  29699, 29562, 29430, 29303, 29180, 29061, 28945, 28833, 28724,
    28618,  28514, 28412, 28313, 28215, 28120, 28026, 27934, 27844, 27755,
    27668,  27582, 27497, 27413, 27331, 27250, 27169, 27090, 27012, 26935,
    26859,  26783, 26708, 26635, 26561, 26489, 26418, 26347, 26276, 26207,
    26138,  26070, 26002, 25935, 25868, 25802, 25737, 25672, 25607, 25543,
    25479,  25416, 25354, 25291, 25230, 25168, 25107, 25047, 24986, 24927,
    24867,  24808, 24749, 24691, 24633, 24575, 24517, 24460, 24403, 24347,
    24291,  24235, 24179, 24124, 24068, 24014, 23959, 23905, 23850, 23797,
    23743,  23690, 23636, 23583, 23531, 23478, 23426, 23374, 23322, 23270,
    23219,  23167, 23116, 23065, 23015, 22964, 22914, 22864, 22814, 22764,
    22714,  22665, 22615, 22566, 22517, 22468, 22419, 22371, 22322, 22274,
    22226,  22178, 22130, 22082, 22035, 21987, 21940, 21892, 21845, 21798,
    21751,  21705, 21658, 21612, 21565, 21519, 21473, 21427, 21381, 21335,
    21289,  21243, 21198, 21152, 21107, 21062, 21017, 20972, 20927, 20882,
    20837,  20792, 20748, 20703, 20659, 20614, 20570, 20526, 20481, 20437,
    20393,  20349, 20306, 20262, 20218, 20175, 20131, 20088, 20044, 20001,
    19957,  19914, 19871, 19828, 19785, 19742, 19699, 19656, 19613, 19571,
    19528,  19485, 19443, 19400, 19358, 19315, 19273, 19231, 19188, 19146,
    19104,  19062, 19020, 18977, 18935, 18894, 18852, 18810, 18768, 18726,
    18684,  18643, 18601, 18559, 18518, 18476, 18434, 18393, 18351, 18310,
    18268,  18227, 18186, 18144, 18103, 18062, 18020, 17979, 17938, 17897,
    17856,  17815, 17773, 17732, 17691, 17650, 17609, 17568, 17527, 17486,
    17445,  17404, 17363, 17322, 17281, 17241, 17200, 17159, 17118, 17077,
    17036,  16996, 16955, 16914, 16873, 16832, 16792, 16751, 16710, 16669,
    16628,  16588, 16547, 16506, 16465, 16425, 16384, 16343, 16303, 16262,
    16221,  16180, 16140, 16099, 16058, 16017, 15976, 15936, 15895, 15854,
    15813,  15772, 15732, 15691, 15650, 15609, 15568, 15527, 15487, 15446,
    15405,  15364, 15323, 15282, 15241, 15200, 15159, 15118, 15077, 15036,
    14995,  14953, 14912, 14871, 14830, 14789, 14748, 14706, 14665, 14624,
    14582,  14541, 14500, 14458, 14417, 14375, 14334, 14292, 14250, 14209,
    14167,  14125, 14084, 14042, 14000, 13958, 13916, 13874, 13833, 13791,
    13748,  13706, 13664, 13622, 13580, 13537, 13495, 13453, 13410, 13368,
    13325,  13283, 13240, 13197, 13155, 13112, 13069, 13026, 12983, 12940,
    12897,  12854, 12811, 12767, 12724, 12680, 12637, 12593, 12550, 12506,
    12462,  12419, 12375, 12331, 12287, 12242, 12198, 12154, 12109, 12065,
    12020,  11976, 11931, 11886, 11841, 11796, 11751, 11706, 11661, 11616,
    11570,  11525, 11479, 11433, 11387, 11341, 11295, 11249, 11203, 11156,
    11110,  11063, 11017, 10970, 10923, 10876, 10828, 10781, 10733, 10686,
    10638,  10590, 10542, 10494, 10446, 10397, 10349, 10300, 10251, 10202,
    10153,  10103, 10054, 10004, 9954,  9904,  9854,  9804,  9753,  9703,
    9652,   9601,  9549,  9498,  9446,  9394,  9342,  9290,  9237,  9185,
    9132,   9078,  9025,  8971,  8918,  8863,  8809,  8754,  8700,  8644,
    8589,   8533,  8477,  8421,  8365,  8308,  8251,  8193,  8135,  8077,
    8019,   7960,  7901,  7841,  7782,  7721,  7661,  7600,  7538,  7477,
    7414,   7352,  7289,  7225,  7161,  7096,  7031,  6966,  6900,  6833,
    6766,   6698,  6630,  6561,  6492,  6421,  6350,  6279,  6207,  6133,
    6060,   5985,  5909,  5833,  5756,  5678,  5599,  5518,  5437,  5355,
    5271,   5186,  5100,  5013,  4924,  4834,  4742,  4648,  4553,  4455,
    4356,   4254,  4150,  4044,  3935,  3823,  3707,  3588,  3465,  3338,
    3206,   3069,  2925,  2774,  2614,  2445,  2263,  2065,  1846,  1598,
    1305,   922,   0,     9,
};

/* sin(ang) / |cos(ang)|: FSCA's sine times SH4ZAM's reciprocal of the
 * cosine's size, FSRRA of its square */
Float angle_sin_over_abs_cos(Angle ang)
{
    shz_sincos_t pair = zam_fsca(ang);

    return shz_invf_fsrra(pair.cos) * pair.sin;
}

Float vector_inner_product(NJS_VECTOR *a, NJS_VECTOR *b)
{
    return shz_vec3_dot(zam_load_vec3(a), zam_load_vec3(b));
}

Float vector_inner_product_across(NJS_VECTOR *a, NJS_VECTOR *b)
{
    return zam_vector_inner_product_across(a, b);
}

/* a and b are read whole before out is written */
void vector_outer_product(NJS_VECTOR *a, NJS_VECTOR *b, NJS_VECTOR *out)
{
    zam_store_vec3(out, shz_vec3_cross(zam_load_vec3(a), zam_load_vec3(b)));
}

Float vector_magnitude(NJS_VECTOR *vector)
{
    return shz_sqrtf_sh4(shz_vec3_magnitude_sqr(zam_load_vec3(vector)));
}

Float vector_magnitude_across(NJS_VECTOR *vector)
{
    return zam_vector_magnitude_across(vector);
}

Float vector_magnitude_squared(NJS_VECTOR *vector)
{
    return shz_vec3_magnitude_sqr(zam_load_vec3(vector));
}

Float vector_magnitude_squared_across(NJS_VECTOR *vector)
{
    return shz_vec3_magnitude_sqr(zam_load_across(vector));
}

Float vector_unit(NJS_VECTOR *vector, NJS_VECTOR *out)
{
    shz_vec3_t unscaled = zam_load_vec3(vector);
    Float scale = shz_vec3_magnitude_inv_fsrra(unscaled);

    zam_store_vec3(out, shz_vec3_scale(unscaled, scale));
    return scale;
}

Float vector_unit_across(NJS_VECTOR *vector, NJS_VECTOR *out)
{
    return zam_vector_unit_across(vector, out);
}

/* a . b times FSRRA's reciprocals of the two lengths. a zero a or b, whose
 * reciprocal is infinite, gives 0 times infinity, a NaN */
Float vector_cosine(NJS_VECTOR *a, NJS_VECTOR *b)
{
    shz_vec3_t va = zam_load_vec3(a);
    shz_vec3_t vb = zam_load_vec3(b);

    return shz_vec3_magnitude_inv_fsrra(va) * shz_vec3_magnitude_inv_fsrra(vb) *
           shz_vec3_dot(va, vb);
}

Float point_distance(NJS_POINT3 *from, NJS_POINT3 *to)
{
    return shz_sqrtf_sh4(
        shz_vec3_distance_sqr(zam_load_vec3(from), zam_load_vec3(to)));
}

Float point_distance_across(NJS_POINT3 *from, NJS_POINT3 *to)
{
    return shz_sqrtf_sh4(
        shz_vec3_distance_sqr(zam_load_across(from), zam_load_across(to)));
}

Float point_distance_squared(NJS_POINT3 *from, NJS_POINT3 *to)
{
    return shz_vec3_distance_sqr(zam_load_vec3(from), zam_load_vec3(to));
}

Float point_distance_squared_across(NJS_POINT3 *from, NJS_POINT3 *to)
{
    return shz_vec3_distance_sqr(zam_load_across(from), zam_load_across(to));
}

/* atan2f's angle times Ninja's units per radian, rounded to the nearest
 * unit. it is worked from |y| and takes y's sign, as math.src's table and
 * octants give it: from -0x8000 to 0x8000, and -0x8000 for a y of 0 and an
 * x below 0 */
Angle angle_arc_tan2(Float y, Float x)
{
    Float angle;
    Sint32 units;

    if (y == 0.0F && x == 0.0F) {
        return (Angle)0x80000000;
    }
    angle = atan2f(shz_fabsf(y), x) * ANGLE_PER_RADIAN;
    units = (Sint32)(angle + 0.5F);
    return y > 0.0F ? units : -units;
}

void point_project_centered(NJS_POINT3 *pos, NJS_POINT3 *out)
{
    Float z = pos->z;
    Float scale;

    out->z = z;
    scale = _nj_screen_.dist / z;
    out->y = _nj_scr_aspect_y_ * scale * pos->y;
    out->x = _nj_scr_aspect_x_ * scale * pos->x;
}

/* SH4ZAM's remainder, truncated toward 0, as math.src's is. it guards no
 * divisor of 0, which gives 0 here as in math.src. where |x| is under
 * 4096|y|, shz_fmodf takes the quotient by FSRRA of y's square, so a y below
 * 2^-63 in size gives a wrong remainder, and one past 2^64 can */
Float float_mod(Float x, Float y)
{
    if (y == 0.0F) {
        return 0.0F;
    }
    return shz_fmodf(x, y);
}

/* the angle for value, from -1 to 1, in a 513-entry table whose middle is
 * entry 256. value times 256, truncated toward 0, is n. the result adds to
 * entry 256 + n the step to the next entry, times the dropped fraction. that
 * fraction keeps value's sign, and the product truncates toward 0 */
ALWAYS_INLINE Angle angle_from_table(const Sint16 *table, Float value)
{
    Float at = 256.0F * value;
    Sint32 entry = (Sint32)at;
    const Sint16 *read = &table[256 + entry];

    at = at - (Float)entry;
    return read[0] + (Sint32)((Float)(read[1] - read[0]) * at);
}

Angle angle_arc_sin(Float sine)
{
    return angle_from_table(asin_table, sine);
}

Angle angle_arc_cos(Float cosine)
{
    return angle_from_table(acos_table, cosine);
}

void point_calc_xy(NJS_MATRIX *matrix, NJS_POINT3 *point, Float *out)
{
    zam_point_calc_xy(matrix, point, out);
}

/* a hair under 1/255, H'3B808080 */
#define PER_255 0x1.0101p-8F

/* the byte of color that starts shift bits above its lowest bit */
#define BYTE(color, shift) (((color) >> (shift)) & 0xff)

void color_to_argb(Uint32 color, NJS_ARGB *argb)
{
    argb->b = (Float)(Sint32)BYTE(color, 0);
    argb->g = (Float)(Sint32)BYTE(color, 8);
    argb->r = (Float)(Sint32)BYTE(color, 16);
    argb->a = (Float)(Sint32)(color >> 24);
}

Uint32 color_from_argb(NJS_ARGB *argb)
{
    return (Uint32)(Sint32)argb->a << 24 | (Uint32)(Sint32)argb->r << 16 |
           (Uint32)(Sint32)argb->g << 8 | (Uint32)(Sint32)argb->b;
}

/* one channel of color_multiply: the two as fractions of 1, multiplied,
 * held to 1 by SH4ZAM's shz_fminf, times 255 and rounded. its
 * product < 1 ? product : 1 gives 1 where math.src's !(1 > product) does */
ALWAYS_INLINE Uint32 channel_multiply(Uint32 color, Uint32 by, int shift)
{
    Float product = shz_fminf((Float)(Sint32)BYTE(color, shift) * PER_255 *
                                  ((Float)(Sint32)BYTE(by, shift) * PER_255),
                              1.0F);

    return (Uint32)(Sint32)(product * 255.0F + 0.5F) << shift;
}

Uint32 color_multiply(Uint32 color, Uint32 by)
{
    return channel_multiply(color, by, 0) | channel_multiply(color, by, 8) |
           channel_multiply(color, by, 16) | channel_multiply(color, by, 24);
}

void color_to_argb_unit(Uint32 color, NJS_ARGB *argb)
{
    argb->b = (Float)(Sint32)BYTE(color, 0) * PER_255;
    argb->g = (Float)(Sint32)BYTE(color, 8) * PER_255;
    argb->r = (Float)(Sint32)BYTE(color, 16) * PER_255;
    argb->a = (Float)(Sint32)(color >> 24) * PER_255;
}

/* each channel times 255 plus 0.5, one FMAC, truncated. SH4ZAM's shz_fmaf
 * is a * b + c, which make dc fuses */
Uint32 color_from_argb_unit(NJS_ARGB *argb)
{
    return (Uint32)(Sint32)shz_fmaf(argb->a, 255.0F, 0.5F) << 24 |
           (Uint32)(Sint32)shz_fmaf(argb->r, 255.0F, 0.5F) << 16 |
           (Uint32)(Sint32)shz_fmaf(argb->g, 255.0F, 0.5F) << 8 |
           (Uint32)(Sint32)shz_fmaf(argb->b, 255.0F, 0.5F);
}

/* count bytes from mem, by memset. a count of 0 or less writes nothing,
 * where math.src's loop, from the last byte down, writes 2^32 bytes below
 * mem for a count of 0. the callers pass the size of a record */
void fill_bytes(void *mem, int value, int count)
{
    if (count > 0) {
        memset(mem, value, (size_t)count);
    }
}

/* eight longs a pass, from the last down. it runs size / 32 passes, or 2^32
 * for a size under 32, as in math.src */
void fill_blocks(void *mem, Uint32 value, int size)
{
    Uint32 *at = (Uint32 *)((Uint8 *)mem + size);
    Uint32 passes = (Uint32)size >> 5;
    int i;

    do {
        for (i = 0; i < 8; i++) {
            *--at = value;
        }
    } while (--passes != 0);
}
