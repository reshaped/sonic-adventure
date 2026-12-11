/* the sound test's banks, with their groups, and the tables that list the
 * banks and their files' names. one more bank, dat_8c93f650, lies in memory
 * between the banks sound_test_banks[37] and sound_test_banks[38] point to.
 * no table names it */
#include <sg_xpt.h>

#include "advertise/sound_test_banks.h"

#define TEXT_1_LENGTH 13
#define TEXT_2_LENGTH 9
#define TEXT_3_LENGTH 13
#define TEXT_4_LENGTH 14
#define TEXT_5_LENGTH 18
#define TEXT_6_LENGTH 15
#define TEXT_7_LENGTH 15
#define TEXT_8_LENGTH 8
#define TEXT_9_LENGTH 15
#define TEXT_10_LENGTH 10
#define TEXT_11_LENGTH 10
#define TEXT_12_LENGTH 10
#define TEXT_13_LENGTH 10
#define TEXT_14_LENGTH 11
#define TEXT_15_LENGTH 11
#define TEXT_16_LENGTH 15
#define TEXT_17_LENGTH 8
#define TEXT_18_LENGTH 9
#define TEXT_19_LENGTH 14
#define TEXT_20_LENGTH 16
#define TEXT_21_LENGTH 12
#define TEXT_22_LENGTH 11
#define TEXT_23_LENGTH 14
#define TEXT_24_LENGTH 10
#define TEXT_25_LENGTH 13
#define TEXT_26_LENGTH 11
#define TEXT_27_LENGTH 11
#define TEXT_28_LENGTH 11
#define TEXT_29_LENGTH 14
#define TEXT_30_LENGTH 9
#define TEXT_31_LENGTH 9
#define TEXT_32_LENGTH 10
#define TEXT_33_LENGTH 14
#define TEXT_34_LENGTH 16
#define TEXT_35_LENGTH 12
#define TEXT_36_LENGTH 12
#define TEXT_37_LENGTH 11
#define TEXT_38_LENGTH 17
#define TEXT_39_LENGTH 15
#define TEXT_40_LENGTH 15
#if REGION > REGION_JAPAN
#define TEXT_41_LENGTH 15
#define TEXT_42_LENGTH 15
#define TEXT_43_LENGTH 16
#define TEXT_44_LENGTH 20
#define TEXT_45_LENGTH 17
#define TEXT_46_LENGTH 17
#define TEXT_47_LENGTH 13
#endif
#include "advertise/sound_test_banks/text.inc"

static Uint8 dat_8c93e1e0[15] = {
#include "advertise/sound_test_banks/dat_8c93e1e0.inc"
};
static Uint8 dat_8c93e1ef[12] = {
#include "advertise/sound_test_banks/dat_8c93e1ef.inc"
};
static struct sound_test_group dat_8c93e1fc[2] = {
#include "advertise/sound_test_banks/dat_8c93e1fc.inc"
};
static Uint8 dat_8c93e20c[2] = {
#include "advertise/sound_test_banks/dat_8c93e20c.inc"
};
static struct sound_test_bank dat_8c93e210 = {
#include "advertise/sound_test_banks/dat_8c93e210.inc"
};
static Uint8 dat_8c93e21c[27] = {
#include "advertise/sound_test_banks/dat_8c93e21c.inc"
};
static Uint8 dat_8c93e237[58] = {
#include "advertise/sound_test_banks/dat_8c93e237.inc"
};
static Uint8 dat_8c93e271[9] = {
#include "advertise/sound_test_banks/dat_8c93e271.inc"
};
static Uint8 dat_8c93e27a[87] = {
#include "advertise/sound_test_banks/dat_8c93e27a.inc"
};
static Uint8 dat_8c93e2d1[4] = {
#include "advertise/sound_test_banks/dat_8c93e2d1.inc"
};
static Uint8 dat_8c93e2d5[8] = {
#include "advertise/sound_test_banks/dat_8c93e2d5.inc"
};
static struct sound_test_group dat_8c93e2e0[6] = {
#include "advertise/sound_test_banks/dat_8c93e2e0.inc"
};
static Uint8 dat_8c93e310[6] = {
#include "advertise/sound_test_banks/dat_8c93e310.inc"
};
static struct sound_test_bank dat_8c93e318 = {
#include "advertise/sound_test_banks/dat_8c93e318.inc"
};
static Uint8 dat_8c93e324[18] = {
#include "advertise/sound_test_banks/dat_8c93e324.inc"
};
static Uint8 dat_8c93e336[15] = {
#include "advertise/sound_test_banks/dat_8c93e336.inc"
};
static struct sound_test_group dat_8c93e348[2] = {
#include "advertise/sound_test_banks/dat_8c93e348.inc"
};
static Uint8 dat_8c93e358[2] = {
#include "advertise/sound_test_banks/dat_8c93e358.inc"
};
static struct sound_test_bank dat_8c93e35c = {
#include "advertise/sound_test_banks/dat_8c93e35c.inc"
};
static Uint8 dat_8c93e368[1] = {
#include "advertise/sound_test_banks/dat_8c93e368.inc"
};
static Uint8 dat_8c93e369[9] = {
#include "advertise/sound_test_banks/dat_8c93e369.inc"
};
static struct sound_test_group dat_8c93e374[2] = {
#include "advertise/sound_test_banks/dat_8c93e374.inc"
};
static Uint8 dat_8c93e384[2] = {
#include "advertise/sound_test_banks/dat_8c93e384.inc"
};
static struct sound_test_bank dat_8c93e388 = {
#include "advertise/sound_test_banks/dat_8c93e388.inc"
};
static Uint8 dat_8c93e394[12] = {
#include "advertise/sound_test_banks/dat_8c93e394.inc"
};
static Uint8 dat_8c93e3a0[23] = {
#include "advertise/sound_test_banks/dat_8c93e3a0.inc"
};
static struct sound_test_group dat_8c93e3b8[2] = {
#include "advertise/sound_test_banks/dat_8c93e3b8.inc"
};
static Uint8 dat_8c93e3c8[2] = {
#include "advertise/sound_test_banks/dat_8c93e3c8.inc"
};
static struct sound_test_bank dat_8c93e3cc = {
#include "advertise/sound_test_banks/dat_8c93e3cc.inc"
};
static Uint8 dat_8c93e3d8[7] = {
#include "advertise/sound_test_banks/dat_8c93e3d8.inc"
};
static Uint8 dat_8c93e3df[14] = {
#include "advertise/sound_test_banks/dat_8c93e3df.inc"
};
static struct sound_test_group dat_8c93e3f0[2] = {
#include "advertise/sound_test_banks/dat_8c93e3f0.inc"
};
static Uint8 dat_8c93e400[2] = {
#include "advertise/sound_test_banks/dat_8c93e400.inc"
};
static struct sound_test_bank dat_8c93e404 = {
#include "advertise/sound_test_banks/dat_8c93e404.inc"
};
static Uint8 dat_8c93e410[5] = {
#include "advertise/sound_test_banks/dat_8c93e410.inc"
};
static Uint8 dat_8c93e415[14] = {
#include "advertise/sound_test_banks/dat_8c93e415.inc"
};
static struct sound_test_group dat_8c93e424[2] = {
#include "advertise/sound_test_banks/dat_8c93e424.inc"
};
static Uint8 dat_8c93e434[2] = {
#include "advertise/sound_test_banks/dat_8c93e434.inc"
};
static struct sound_test_bank dat_8c93e438 = {
#include "advertise/sound_test_banks/dat_8c93e438.inc"
};
static Uint8 dat_8c93e444[38] = {
#include "advertise/sound_test_banks/dat_8c93e444.inc"
};
static Uint8 dat_8c93e46a[5] = {
#include "advertise/sound_test_banks/dat_8c93e46a.inc"
};
static Uint8 dat_8c93e46f[23] = {
#include "advertise/sound_test_banks/dat_8c93e46f.inc"
};
static Uint8 dat_8c93e486[14] = {
#include "advertise/sound_test_banks/dat_8c93e486.inc"
};
static Uint8 dat_8c93e494[1] = {
#include "advertise/sound_test_banks/dat_8c93e494.inc"
};
static struct sound_test_group dat_8c93e498[5] = {
#include "advertise/sound_test_banks/dat_8c93e498.inc"
};
static Uint8 dat_8c93e4c0[5] = {
#include "advertise/sound_test_banks/dat_8c93e4c0.inc"
};
static struct sound_test_bank dat_8c93e4c8 = {
#include "advertise/sound_test_banks/dat_8c93e4c8.inc"
};
#if REGION <= REGION_JAPAN
static Uint8 dat_8c93e4d4[79] = {
#include "advertise/sound_test_banks/dat_8c93e4d4.inc"
};
#else
static Uint8 dat_8c93e4d4[38] = {
#include "advertise/sound_test_banks/dat_8c93e4d4.inc"
};
#endif
static Uint8 dat_8c93e523[23] = {
#include "advertise/sound_test_banks/dat_8c93e523.inc"
};
static Uint8 dat_8c93e53a[14] = {
#include "advertise/sound_test_banks/dat_8c93e53a.inc"
};
static Uint8 dat_8c93e548[2] = {
#include "advertise/sound_test_banks/dat_8c93e548.inc"
};
static struct sound_test_group dat_8c93e54c[4] = {
#include "advertise/sound_test_banks/dat_8c93e54c.inc"
};
static Uint8 dat_8c93e56c[4] = {
#include "advertise/sound_test_banks/dat_8c93e56c.inc"
};
static struct sound_test_bank dat_8c93e570 = {
#include "advertise/sound_test_banks/dat_8c93e570.inc"
};
static Uint8 dat_8c93e57c[38] = {
#include "advertise/sound_test_banks/dat_8c93e57c.inc"
};
static Uint8 dat_8c93e5a2[11] = {
#include "advertise/sound_test_banks/dat_8c93e5a2.inc"
};
static Uint8 dat_8c93e5ad[23] = {
#include "advertise/sound_test_banks/dat_8c93e5ad.inc"
};
static Uint8 dat_8c93e5c4[14] = {
#include "advertise/sound_test_banks/dat_8c93e5c4.inc"
};
static Uint8 dat_8c93e5d2[5] = {
#include "advertise/sound_test_banks/dat_8c93e5d2.inc"
};
static struct sound_test_group dat_8c93e5d8[5] = {
#include "advertise/sound_test_banks/dat_8c93e5d8.inc"
};
static Uint8 dat_8c93e600[5] = {
#include "advertise/sound_test_banks/dat_8c93e600.inc"
};
static struct sound_test_bank dat_8c93e608 = {
#include "advertise/sound_test_banks/dat_8c93e608.inc"
};
static Uint8 dat_8c93e614[38] = {
#include "advertise/sound_test_banks/dat_8c93e614.inc"
};
static Uint8 dat_8c93e63a[20] = {
#include "advertise/sound_test_banks/dat_8c93e63a.inc"
};
static Uint8 dat_8c93e64e[23] = {
#include "advertise/sound_test_banks/dat_8c93e64e.inc"
};
static Uint8 dat_8c93e665[14] = {
#include "advertise/sound_test_banks/dat_8c93e665.inc"
};
static Uint8 dat_8c93e673[5] = {
#include "advertise/sound_test_banks/dat_8c93e673.inc"
};
static struct sound_test_group dat_8c93e678[5] = {
#include "advertise/sound_test_banks/dat_8c93e678.inc"
};
static Uint8 dat_8c93e6a0[5] = {
#include "advertise/sound_test_banks/dat_8c93e6a0.inc"
};
static struct sound_test_bank dat_8c93e6a8 = {
#include "advertise/sound_test_banks/dat_8c93e6a8.inc"
};
static Uint8 dat_8c93e6b4[38] = {
#include "advertise/sound_test_banks/dat_8c93e6b4.inc"
};
static Uint8 dat_8c93e6da[16] = {
#include "advertise/sound_test_banks/dat_8c93e6da.inc"
};
static Uint8 dat_8c93e6ea[23] = {
#include "advertise/sound_test_banks/dat_8c93e6ea.inc"
};
static Uint8 dat_8c93e701[14] = {
#include "advertise/sound_test_banks/dat_8c93e701.inc"
};
static Uint8 dat_8c93e70f[5] = {
#include "advertise/sound_test_banks/dat_8c93e70f.inc"
};
static struct sound_test_group dat_8c93e714[5] = {
#include "advertise/sound_test_banks/dat_8c93e714.inc"
};
static Uint8 dat_8c93e73c[5] = {
#include "advertise/sound_test_banks/dat_8c93e73c.inc"
};
static struct sound_test_bank dat_8c93e744 = {
#include "advertise/sound_test_banks/dat_8c93e744.inc"
};
static Uint8 dat_8c93e750[38] = {
#include "advertise/sound_test_banks/dat_8c93e750.inc"
};
static Uint8 dat_8c93e776[25] = {
#include "advertise/sound_test_banks/dat_8c93e776.inc"
};
static Uint8 dat_8c93e78f[23] = {
#include "advertise/sound_test_banks/dat_8c93e78f.inc"
};
static Uint8 dat_8c93e7a6[14] = {
#include "advertise/sound_test_banks/dat_8c93e7a6.inc"
};
static Uint8 dat_8c93e7b4[4] = {
#include "advertise/sound_test_banks/dat_8c93e7b4.inc"
};
static struct sound_test_group dat_8c93e7b8[5] = {
#include "advertise/sound_test_banks/dat_8c93e7b8.inc"
};
static Uint8 dat_8c93e7e0[5] = {
#include "advertise/sound_test_banks/dat_8c93e7e0.inc"
};
static struct sound_test_bank dat_8c93e7e8 = {
#include "advertise/sound_test_banks/dat_8c93e7e8.inc"
};
static Uint8 dat_8c93e7f4[38] = {
#include "advertise/sound_test_banks/dat_8c93e7f4.inc"
};
static Uint8 dat_8c93e81a[9] = {
#include "advertise/sound_test_banks/dat_8c93e81a.inc"
};
static Uint8 dat_8c93e823[23] = {
#include "advertise/sound_test_banks/dat_8c93e823.inc"
};
static Uint8 dat_8c93e83a[14] = {
#include "advertise/sound_test_banks/dat_8c93e83a.inc"
};
static Uint8 dat_8c93e848[4] = {
#include "advertise/sound_test_banks/dat_8c93e848.inc"
};
static struct sound_test_group dat_8c93e84c[5] = {
#include "advertise/sound_test_banks/dat_8c93e84c.inc"
};
static Uint8 dat_8c93e874[5] = {
#include "advertise/sound_test_banks/dat_8c93e874.inc"
};
static struct sound_test_bank dat_8c93e87c = {
#include "advertise/sound_test_banks/dat_8c93e87c.inc"
};
static Uint8 dat_8c93e888[38] = {
#include "advertise/sound_test_banks/dat_8c93e888.inc"
};
static Uint8 dat_8c93e8ae[16] = {
#include "advertise/sound_test_banks/dat_8c93e8ae.inc"
};
static Uint8 dat_8c93e8be[23] = {
#include "advertise/sound_test_banks/dat_8c93e8be.inc"
};
static Uint8 dat_8c93e8d5[14] = {
#include "advertise/sound_test_banks/dat_8c93e8d5.inc"
};
static Uint8 dat_8c93e8e3[4] = {
#include "advertise/sound_test_banks/dat_8c93e8e3.inc"
};
static struct sound_test_group dat_8c93e8e8[5] = {
#include "advertise/sound_test_banks/dat_8c93e8e8.inc"
};
static Uint8 dat_8c93e910[5] = {
#include "advertise/sound_test_banks/dat_8c93e910.inc"
};
static struct sound_test_bank dat_8c93e918 = {
#include "advertise/sound_test_banks/dat_8c93e918.inc"
};
static Uint8 dat_8c93e924[38] = {
#include "advertise/sound_test_banks/dat_8c93e924.inc"
};
static Uint8 dat_8c93e94a[19] = {
#include "advertise/sound_test_banks/dat_8c93e94a.inc"
};
static Uint8 dat_8c93e95d[23] = {
#include "advertise/sound_test_banks/dat_8c93e95d.inc"
};
static Uint8 dat_8c93e974[14] = {
#include "advertise/sound_test_banks/dat_8c93e974.inc"
};
static Uint8 dat_8c93e982[5] = {
#include "advertise/sound_test_banks/dat_8c93e982.inc"
};
static struct sound_test_group dat_8c93e988[5] = {
#include "advertise/sound_test_banks/dat_8c93e988.inc"
};
static Uint8 dat_8c93e9b0[5] = {
#include "advertise/sound_test_banks/dat_8c93e9b0.inc"
};
static struct sound_test_bank dat_8c93e9b8 = {
#include "advertise/sound_test_banks/dat_8c93e9b8.inc"
};
static Uint8 dat_8c93e9c4[38] = {
#include "advertise/sound_test_banks/dat_8c93e9c4.inc"
};
static Uint8 dat_8c93e9ea[12] = {
#include "advertise/sound_test_banks/dat_8c93e9ea.inc"
};
static Uint8 dat_8c93e9f6[23] = {
#include "advertise/sound_test_banks/dat_8c93e9f6.inc"
};
static Uint8 dat_8c93ea0d[19] = {
#include "advertise/sound_test_banks/dat_8c93ea0d.inc"
};
static Uint8 dat_8c93ea20[7] = {
#include "advertise/sound_test_banks/dat_8c93ea20.inc"
};
static struct sound_test_group dat_8c93ea28[5] = {
#include "advertise/sound_test_banks/dat_8c93ea28.inc"
};
static Uint8 dat_8c93ea50[5] = {
#include "advertise/sound_test_banks/dat_8c93ea50.inc"
};
static struct sound_test_bank dat_8c93ea58 = {
#include "advertise/sound_test_banks/dat_8c93ea58.inc"
};
static Uint8 dat_8c93ea64[38] = {
#include "advertise/sound_test_banks/dat_8c93ea64.inc"
};
static Uint8 dat_8c93ea8a[12] = {
#include "advertise/sound_test_banks/dat_8c93ea8a.inc"
};
static Uint8 dat_8c93ea96[23] = {
#include "advertise/sound_test_banks/dat_8c93ea96.inc"
};
static Uint8 dat_8c93eaad[19] = {
#include "advertise/sound_test_banks/dat_8c93eaad.inc"
};
static Uint8 dat_8c93eac0[7] = {
#include "advertise/sound_test_banks/dat_8c93eac0.inc"
};
static struct sound_test_group dat_8c93eac8[5] = {
#include "advertise/sound_test_banks/dat_8c93eac8.inc"
};
static Uint8 dat_8c93eaf0[5] = {
#include "advertise/sound_test_banks/dat_8c93eaf0.inc"
};
static struct sound_test_bank dat_8c93eaf8 = {
#include "advertise/sound_test_banks/dat_8c93eaf8.inc"
};
static Uint8 dat_8c93eb04[38] = {
#include "advertise/sound_test_banks/dat_8c93eb04.inc"
};
static Uint8 dat_8c93eb2a[27] = {
#include "advertise/sound_test_banks/dat_8c93eb2a.inc"
};
static Uint8 dat_8c93eb45[23] = {
#include "advertise/sound_test_banks/dat_8c93eb45.inc"
};
static Uint8 dat_8c93eb5c[19] = {
#include "advertise/sound_test_banks/dat_8c93eb5c.inc"
};
static Uint8 dat_8c93eb6f[7] = {
#include "advertise/sound_test_banks/dat_8c93eb6f.inc"
};
static struct sound_test_group dat_8c93eb78[5] = {
#include "advertise/sound_test_banks/dat_8c93eb78.inc"
};
static Uint8 dat_8c93eba0[5] = {
#include "advertise/sound_test_banks/dat_8c93eba0.inc"
};
static struct sound_test_bank dat_8c93eba8 = {
#include "advertise/sound_test_banks/dat_8c93eba8.inc"
};
static Uint8 dat_8c93ebb4[38] = {
#include "advertise/sound_test_banks/dat_8c93ebb4.inc"
};
static Uint8 dat_8c93ebda[9] = {
#include "advertise/sound_test_banks/dat_8c93ebda.inc"
};
static Uint8 dat_8c93ebe3[23] = {
#include "advertise/sound_test_banks/dat_8c93ebe3.inc"
};
static Uint8 dat_8c93ebfa[14] = {
#include "advertise/sound_test_banks/dat_8c93ebfa.inc"
};
static Uint8 dat_8c93ec08[3] = {
#include "advertise/sound_test_banks/dat_8c93ec08.inc"
};
static struct sound_test_group dat_8c93ec0c[5] = {
#include "advertise/sound_test_banks/dat_8c93ec0c.inc"
};
static Uint8 dat_8c93ec34[5] = {
#include "advertise/sound_test_banks/dat_8c93ec34.inc"
};
static struct sound_test_bank dat_8c93ec3c = {
#include "advertise/sound_test_banks/dat_8c93ec3c.inc"
};
static Uint8 dat_8c93ec48[38] = {
#include "advertise/sound_test_banks/dat_8c93ec48.inc"
};
static Uint8 dat_8c93ec6e[23] = {
#include "advertise/sound_test_banks/dat_8c93ec6e.inc"
};
static Uint8 dat_8c93ec85[21] = {
#include "advertise/sound_test_banks/dat_8c93ec85.inc"
};
static Uint8 dat_8c93ec9a[20] = {
#include "advertise/sound_test_banks/dat_8c93ec9a.inc"
};
static Uint8 dat_8c93ecae[4] = {
#include "advertise/sound_test_banks/dat_8c93ecae.inc"
};
static struct sound_test_group dat_8c93ecb4[5] = {
#include "advertise/sound_test_banks/dat_8c93ecb4.inc"
};
static Uint8 dat_8c93ecdc[5] = {
#include "advertise/sound_test_banks/dat_8c93ecdc.inc"
};
static struct sound_test_bank dat_8c93ece4 = {
#include "advertise/sound_test_banks/dat_8c93ece4.inc"
};
static Uint8 dat_8c93ecf0[38] = {
#include "advertise/sound_test_banks/dat_8c93ecf0.inc"
};
static Uint8 dat_8c93ed16[29] = {
#include "advertise/sound_test_banks/dat_8c93ed16.inc"
};
static Uint8 dat_8c93ed33[23] = {
#include "advertise/sound_test_banks/dat_8c93ed33.inc"
};
static Uint8 dat_8c93ed4a[14] = {
#include "advertise/sound_test_banks/dat_8c93ed4a.inc"
};
static Uint8 dat_8c93ed58[2] = {
#include "advertise/sound_test_banks/dat_8c93ed58.inc"
};
static struct sound_test_group dat_8c93ed5c[5] = {
#include "advertise/sound_test_banks/dat_8c93ed5c.inc"
};
static Uint8 dat_8c93ed84[5] = {
#include "advertise/sound_test_banks/dat_8c93ed84.inc"
};
static struct sound_test_bank dat_8c93ed8c = {
#include "advertise/sound_test_banks/dat_8c93ed8c.inc"
};
static Uint8 dat_8c93ed98[38] = {
#include "advertise/sound_test_banks/dat_8c93ed98.inc"
};
static Uint8 dat_8c93edbe[32] = {
#include "advertise/sound_test_banks/dat_8c93edbe.inc"
};
static Uint8 dat_8c93edde[23] = {
#include "advertise/sound_test_banks/dat_8c93edde.inc"
};
static Uint8 dat_8c93edf5[14] = {
#include "advertise/sound_test_banks/dat_8c93edf5.inc"
};
static Uint8 dat_8c93ee03[5] = {
#include "advertise/sound_test_banks/dat_8c93ee03.inc"
};
static struct sound_test_group dat_8c93ee08[5] = {
#include "advertise/sound_test_banks/dat_8c93ee08.inc"
};
static Uint8 dat_8c93ee30[5] = {
#include "advertise/sound_test_banks/dat_8c93ee30.inc"
};
static struct sound_test_bank dat_8c93ee38 = {
#include "advertise/sound_test_banks/dat_8c93ee38.inc"
};
static Uint8 dat_8c93ee44[38] = {
#include "advertise/sound_test_banks/dat_8c93ee44.inc"
};
static Uint8 dat_8c93ee6a[29] = {
#include "advertise/sound_test_banks/dat_8c93ee6a.inc"
};
static Uint8 dat_8c93ee87[23] = {
#include "advertise/sound_test_banks/dat_8c93ee87.inc"
};
static Uint8 dat_8c93ee9e[20] = {
#include "advertise/sound_test_banks/dat_8c93ee9e.inc"
};
static Uint8 dat_8c93eeb2[2] = {
#include "advertise/sound_test_banks/dat_8c93eeb2.inc"
};
static struct sound_test_group dat_8c93eeb4[5] = {
#include "advertise/sound_test_banks/dat_8c93eeb4.inc"
};
static Uint8 dat_8c93eedc[5] = {
#include "advertise/sound_test_banks/dat_8c93eedc.inc"
};
static struct sound_test_bank dat_8c93eee4 = {
#include "advertise/sound_test_banks/dat_8c93eee4.inc"
};
static Uint8 dat_8c93eef0[38] = {
#include "advertise/sound_test_banks/dat_8c93eef0.inc"
};
static Uint8 dat_8c93ef16[14] = {
#include "advertise/sound_test_banks/dat_8c93ef16.inc"
};
static Uint8 dat_8c93ef24[23] = {
#include "advertise/sound_test_banks/dat_8c93ef24.inc"
};
static Uint8 dat_8c93ef3b[14] = {
#include "advertise/sound_test_banks/dat_8c93ef3b.inc"
};
static Uint8 dat_8c93ef49[1] = {
#include "advertise/sound_test_banks/dat_8c93ef49.inc"
};
static struct sound_test_group dat_8c93ef4c[5] = {
#include "advertise/sound_test_banks/dat_8c93ef4c.inc"
};
static Uint8 dat_8c93ef74[5] = {
#include "advertise/sound_test_banks/dat_8c93ef74.inc"
};
static struct sound_test_bank dat_8c93ef7c = {
#include "advertise/sound_test_banks/dat_8c93ef7c.inc"
};
static Uint8 dat_8c93ef88[38] = {
#include "advertise/sound_test_banks/dat_8c93ef88.inc"
};
static Uint8 dat_8c93efae[13] = {
#include "advertise/sound_test_banks/dat_8c93efae.inc"
};
static Uint8 dat_8c93efbb[23] = {
#include "advertise/sound_test_banks/dat_8c93efbb.inc"
};
static Uint8 dat_8c93efd2[14] = {
#include "advertise/sound_test_banks/dat_8c93efd2.inc"
};
static Uint8 dat_8c93efe0[7] = {
#include "advertise/sound_test_banks/dat_8c93efe0.inc"
};
static struct sound_test_group dat_8c93efe8[5] = {
#include "advertise/sound_test_banks/dat_8c93efe8.inc"
};
static Uint8 dat_8c93f010[5] = {
#include "advertise/sound_test_banks/dat_8c93f010.inc"
};
static struct sound_test_bank dat_8c93f018 = {
#include "advertise/sound_test_banks/dat_8c93f018.inc"
};
static Uint8 dat_8c93f024[38] = {
#include "advertise/sound_test_banks/dat_8c93f024.inc"
};
static Uint8 dat_8c93f04a[18] = {
#include "advertise/sound_test_banks/dat_8c93f04a.inc"
};
static Uint8 dat_8c93f05c[23] = {
#include "advertise/sound_test_banks/dat_8c93f05c.inc"
};
static Uint8 dat_8c93f073[14] = {
#include "advertise/sound_test_banks/dat_8c93f073.inc"
};
static Uint8 dat_8c93f081[7] = {
#include "advertise/sound_test_banks/dat_8c93f081.inc"
};
static struct sound_test_group dat_8c93f088[5] = {
#include "advertise/sound_test_banks/dat_8c93f088.inc"
};
static Uint8 dat_8c93f0b0[5] = {
#include "advertise/sound_test_banks/dat_8c93f0b0.inc"
};
static struct sound_test_bank dat_8c93f0b8 = {
#include "advertise/sound_test_banks/dat_8c93f0b8.inc"
};
static Uint8 dat_8c93f0c4[38] = {
#include "advertise/sound_test_banks/dat_8c93f0c4.inc"
};
static Uint8 dat_8c93f0ea[17] = {
#include "advertise/sound_test_banks/dat_8c93f0ea.inc"
};
static Uint8 dat_8c93f0fb[23] = {
#include "advertise/sound_test_banks/dat_8c93f0fb.inc"
};
static Uint8 dat_8c93f112[14] = {
#include "advertise/sound_test_banks/dat_8c93f112.inc"
};
static Uint8 dat_8c93f120[7] = {
#include "advertise/sound_test_banks/dat_8c93f120.inc"
};
static struct sound_test_group dat_8c93f128[5] = {
#include "advertise/sound_test_banks/dat_8c93f128.inc"
};
static Uint8 dat_8c93f150[5] = {
#include "advertise/sound_test_banks/dat_8c93f150.inc"
};
static struct sound_test_bank dat_8c93f158 = {
#include "advertise/sound_test_banks/dat_8c93f158.inc"
};
static Uint8 dat_8c93f164[38] = {
#include "advertise/sound_test_banks/dat_8c93f164.inc"
};
static Uint8 dat_8c93f18a[18] = {
#include "advertise/sound_test_banks/dat_8c93f18a.inc"
};
static Uint8 dat_8c93f19c[23] = {
#include "advertise/sound_test_banks/dat_8c93f19c.inc"
};
static Uint8 dat_8c93f1b3[14] = {
#include "advertise/sound_test_banks/dat_8c93f1b3.inc"
};
static Uint8 dat_8c93f1c1[8] = {
#include "advertise/sound_test_banks/dat_8c93f1c1.inc"
};
static struct sound_test_group dat_8c93f1cc[5] = {
#include "advertise/sound_test_banks/dat_8c93f1cc.inc"
};
static Uint8 dat_8c93f1f4[5] = {
#include "advertise/sound_test_banks/dat_8c93f1f4.inc"
};
static struct sound_test_bank dat_8c93f1fc = {
#include "advertise/sound_test_banks/dat_8c93f1fc.inc"
};
static Uint8 dat_8c93f208[21] = {
#include "advertise/sound_test_banks/dat_8c93f208.inc"
};
static Uint8 dat_8c93f21d[15] = {
#include "advertise/sound_test_banks/dat_8c93f21d.inc"
};
static struct sound_test_group dat_8c93f22c[2] = {
#include "advertise/sound_test_banks/dat_8c93f22c.inc"
};
static Uint8 dat_8c93f23c[2] = {
#include "advertise/sound_test_banks/dat_8c93f23c.inc"
};
static struct sound_test_bank dat_8c93f240 = {
#include "advertise/sound_test_banks/dat_8c93f240.inc"
};
static Uint8 dat_8c93f24c[15] = {
#include "advertise/sound_test_banks/dat_8c93f24c.inc"
};
static Uint8 dat_8c93f25b[12] = {
#include "advertise/sound_test_banks/dat_8c93f25b.inc"
};
static struct sound_test_group dat_8c93f268[2] = {
#include "advertise/sound_test_banks/dat_8c93f268.inc"
};
static Uint8 dat_8c93f278[2] = {
#include "advertise/sound_test_banks/dat_8c93f278.inc"
};
static struct sound_test_bank dat_8c93f27c = {
#include "advertise/sound_test_banks/dat_8c93f27c.inc"
};
static Uint8 dat_8c93f288[1] = {
#include "advertise/sound_test_banks/dat_8c93f288.inc"
};
static Uint8 dat_8c93f289[9] = {
#include "advertise/sound_test_banks/dat_8c93f289.inc"
};
static struct sound_test_group dat_8c93f294[2] = {
#include "advertise/sound_test_banks/dat_8c93f294.inc"
};
static Uint8 dat_8c93f2a4[2] = {
#include "advertise/sound_test_banks/dat_8c93f2a4.inc"
};
static struct sound_test_bank dat_8c93f2a8 = {
#include "advertise/sound_test_banks/dat_8c93f2a8.inc"
};
static Uint8 dat_8c93f2b4[12] = {
#include "advertise/sound_test_banks/dat_8c93f2b4.inc"
};
static Uint8 dat_8c93f2c0[23] = {
#include "advertise/sound_test_banks/dat_8c93f2c0.inc"
};
static struct sound_test_group dat_8c93f2d8[2] = {
#include "advertise/sound_test_banks/dat_8c93f2d8.inc"
};
static Uint8 dat_8c93f2e8[2] = {
#include "advertise/sound_test_banks/dat_8c93f2e8.inc"
};
static struct sound_test_bank dat_8c93f2ec = {
#include "advertise/sound_test_banks/dat_8c93f2ec.inc"
};
static Uint8 dat_8c93f2f8[8] = {
#include "advertise/sound_test_banks/dat_8c93f2f8.inc"
};
static Uint8 dat_8c93f300[28] = {
#include "advertise/sound_test_banks/dat_8c93f300.inc"
};
static struct sound_test_group dat_8c93f31c[2] = {
#include "advertise/sound_test_banks/dat_8c93f31c.inc"
};
static Uint8 dat_8c93f32c[2] = {
#include "advertise/sound_test_banks/dat_8c93f32c.inc"
};
static struct sound_test_bank dat_8c93f330 = {
#include "advertise/sound_test_banks/dat_8c93f330.inc"
};
static Uint8 dat_8c93f33c[38] = {
#include "advertise/sound_test_banks/dat_8c93f33c.inc"
};
static Uint8 dat_8c93f362[7] = {
#include "advertise/sound_test_banks/dat_8c93f362.inc"
};
static Uint8 dat_8c93f369[23] = {
#include "advertise/sound_test_banks/dat_8c93f369.inc"
};
static Uint8 dat_8c93f380[14] = {
#include "advertise/sound_test_banks/dat_8c93f380.inc"
};
static Uint8 dat_8c93f38e[4] = {
#include "advertise/sound_test_banks/dat_8c93f38e.inc"
};
static struct sound_test_group dat_8c93f394[5] = {
#include "advertise/sound_test_banks/dat_8c93f394.inc"
};
static Uint8 dat_8c93f3bc[5] = {
#include "advertise/sound_test_banks/dat_8c93f3bc.inc"
};
static struct sound_test_bank dat_8c93f3c4 = {
#include "advertise/sound_test_banks/dat_8c93f3c4.inc"
};
static Uint8 dat_8c93f3d0[38] = {
#include "advertise/sound_test_banks/dat_8c93f3d0.inc"
};
static Uint8 dat_8c93f3f6[18] = {
#include "advertise/sound_test_banks/dat_8c93f3f6.inc"
};
static Uint8 dat_8c93f408[23] = {
#include "advertise/sound_test_banks/dat_8c93f408.inc"
};
static Uint8 dat_8c93f41f[19] = {
#include "advertise/sound_test_banks/dat_8c93f41f.inc"
};
static Uint8 dat_8c93f432[7] = {
#include "advertise/sound_test_banks/dat_8c93f432.inc"
};
static struct sound_test_group dat_8c93f43c[5] = {
#include "advertise/sound_test_banks/dat_8c93f43c.inc"
};
static Uint8 dat_8c93f464[5] = {
#include "advertise/sound_test_banks/dat_8c93f464.inc"
};
static struct sound_test_bank dat_8c93f46c = {
#include "advertise/sound_test_banks/dat_8c93f46c.inc"
};
static Uint8 dat_8c93f478[38] = {
#include "advertise/sound_test_banks/dat_8c93f478.inc"
};
static Uint8 dat_8c93f49e[29] = {
#include "advertise/sound_test_banks/dat_8c93f49e.inc"
};
static Uint8 dat_8c93f4bb[23] = {
#include "advertise/sound_test_banks/dat_8c93f4bb.inc"
};
static Uint8 dat_8c93f4d2[19] = {
#include "advertise/sound_test_banks/dat_8c93f4d2.inc"
};
static Uint8 dat_8c93f4e5[6] = {
#include "advertise/sound_test_banks/dat_8c93f4e5.inc"
};
static struct sound_test_group dat_8c93f4ec[5] = {
#include "advertise/sound_test_banks/dat_8c93f4ec.inc"
};
static Uint8 dat_8c93f514[5] = {
#include "advertise/sound_test_banks/dat_8c93f514.inc"
};
static struct sound_test_bank dat_8c93f51c = {
#include "advertise/sound_test_banks/dat_8c93f51c.inc"
};
static Uint8 dat_8c93f528[38] = {
#include "advertise/sound_test_banks/dat_8c93f528.inc"
};
static Uint8 dat_8c93f54e[23] = {
#include "advertise/sound_test_banks/dat_8c93f54e.inc"
};
static Uint8 dat_8c93f565[23] = {
#include "advertise/sound_test_banks/dat_8c93f565.inc"
};
static Uint8 dat_8c93f57c[14] = {
#include "advertise/sound_test_banks/dat_8c93f57c.inc"
};
static Uint8 dat_8c93f58a[5] = {
#include "advertise/sound_test_banks/dat_8c93f58a.inc"
};
static struct sound_test_group dat_8c93f590[5] = {
#include "advertise/sound_test_banks/dat_8c93f590.inc"
};
static Uint8 dat_8c93f5b8[5] = {
#include "advertise/sound_test_banks/dat_8c93f5b8.inc"
};
static struct sound_test_bank dat_8c93f5c0 = {
#include "advertise/sound_test_banks/dat_8c93f5c0.inc"
};
static Uint8 dat_8c93f5cc[39] = {
#include "advertise/sound_test_banks/dat_8c93f5cc.inc"
};
static Uint8 dat_8c93f5f3[10] = {
#include "advertise/sound_test_banks/dat_8c93f5f3.inc"
};
static Uint8 dat_8c93f5fd[22] = {
#include "advertise/sound_test_banks/dat_8c93f5fd.inc"
};
static Uint8 dat_8c93f613[5] = {
#include "advertise/sound_test_banks/dat_8c93f613.inc"
};
static Uint8 dat_8c93f618[6] = {
#include "advertise/sound_test_banks/dat_8c93f618.inc"
};
static struct sound_test_group dat_8c93f620[5] = {
#include "advertise/sound_test_banks/dat_8c93f620.inc"
};
static Uint8 dat_8c93f648[5] = {
#include "advertise/sound_test_banks/dat_8c93f648.inc"
};
/* the bank no table names. SHC keeps a static nothing reads where it is
 * defined */
static struct sound_test_bank dat_8c93f650 = {
#include "advertise/sound_test_banks/dat_8c93f650.inc"
};
static Uint8 dat_8c93f65c[38] = {
#include "advertise/sound_test_banks/dat_8c93f65c.inc"
};
static Uint8 dat_8c93f682[24] = {
#include "advertise/sound_test_banks/dat_8c93f682.inc"
};
static Uint8 dat_8c93f69a[23] = {
#include "advertise/sound_test_banks/dat_8c93f69a.inc"
};
static Uint8 dat_8c93f6b1[14] = {
#include "advertise/sound_test_banks/dat_8c93f6b1.inc"
};
static Uint8 dat_8c93f6bf[1] = {
#include "advertise/sound_test_banks/dat_8c93f6bf.inc"
};
static struct sound_test_group dat_8c93f6c0[5] = {
#include "advertise/sound_test_banks/dat_8c93f6c0.inc"
};
static Uint8 dat_8c93f6e8[5] = {
#include "advertise/sound_test_banks/dat_8c93f6e8.inc"
};
static struct sound_test_bank dat_8c93f6f0 = {
#include "advertise/sound_test_banks/dat_8c93f6f0.inc"
};
static Uint8 dat_8c93f6fc[38] = {
#include "advertise/sound_test_banks/dat_8c93f6fc.inc"
};
static Uint8 dat_8c93f722[10] = {
#include "advertise/sound_test_banks/dat_8c93f722.inc"
};
static Uint8 dat_8c93f72c[23] = {
#include "advertise/sound_test_banks/dat_8c93f72c.inc"
};
static Uint8 dat_8c93f743[14] = {
#include "advertise/sound_test_banks/dat_8c93f743.inc"
};
static Uint8 dat_8c93f751[4] = {
#include "advertise/sound_test_banks/dat_8c93f751.inc"
};
static struct sound_test_group dat_8c93f758[5] = {
#include "advertise/sound_test_banks/dat_8c93f758.inc"
};
static Uint8 dat_8c93f780[5] = {
#include "advertise/sound_test_banks/dat_8c93f780.inc"
};
static struct sound_test_bank dat_8c93f788 = {
#include "advertise/sound_test_banks/dat_8c93f788.inc"
};
char *sound_test_bank_files[SOUND_TEST_BANKS] = {
    TEXT_1,  TEXT_2,  TEXT_3,  TEXT_4,  TEXT_5,  TEXT_6,  TEXT_7,  TEXT_8,
    TEXT_9,  TEXT_10, TEXT_11, TEXT_12, TEXT_13, TEXT_14, TEXT_15, TEXT_16,
    TEXT_17, TEXT_18, TEXT_19, TEXT_20, TEXT_21, TEXT_22, TEXT_23, TEXT_24,
    TEXT_25, TEXT_26, TEXT_27, TEXT_28, TEXT_29, TEXT_30, TEXT_31, TEXT_32,
    TEXT_33, TEXT_34, TEXT_35, TEXT_36, TEXT_37, TEXT_38, TEXT_39, TEXT_40,
};
struct sound_test_bank *sound_test_banks[SOUND_TEST_BANKS] = {
#include "advertise/sound_test_banks/sound_test_banks.inc"
};
#if REGION > REGION_JAPAN
/* the files in the other languages than Japanese: the English names of the
 * banks that have them, the Japanese names of the rest, whose strings the
 * compilation shares */
char *sound_test_english_bank_files[SOUND_TEST_BANKS] = {
    TEXT_41, TEXT_2,  TEXT_42, TEXT_43, TEXT_44, TEXT_45, TEXT_46, TEXT_8,
    TEXT_9,  TEXT_10, TEXT_11, TEXT_12, TEXT_13, TEXT_14, TEXT_15, TEXT_16,
    TEXT_17, TEXT_18, TEXT_19, TEXT_20, TEXT_21, TEXT_22, TEXT_23, TEXT_24,
    TEXT_25, TEXT_26, TEXT_27, TEXT_28, TEXT_29, TEXT_30, TEXT_31, TEXT_32,
    TEXT_33, TEXT_34, TEXT_35, TEXT_36, TEXT_47, TEXT_38, TEXT_39, TEXT_40,
};
#endif
