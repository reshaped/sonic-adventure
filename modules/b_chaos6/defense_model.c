/* the guard flash's model: chaos6_defense_object and its one child */
#include <ninja.h>
#include <sg_xpt.h>

#include "b_chaos6/defense_model.h"

static NJS_MATERIAL dat_0c952e20[1] = {
#include "b_chaos6/defense_model/dat_0c952e20.inc"
};
static Sint16 dat_0c952e34[17] = {
#include "b_chaos6/defense_model/dat_0c952e34.inc"
};
static Sint16 dat_0c952e56[33] = {
#include "b_chaos6/defense_model/dat_0c952e56.inc"
};
static NJS_COLOR dat_0c952e98[14] = {
#include "b_chaos6/defense_model/dat_0c952e98.inc"
};
static NJS_COLOR dat_0c952ed0[32] = {
#include "b_chaos6/defense_model/dat_0c952ed0.inc"
};
static NJS_MESHSET dat_0c952f50[2] = {
#include "b_chaos6/defense_model/dat_0c952f50.inc"
};
static NJS_POINT3 dat_0c952f80[17] = {
#include "b_chaos6/defense_model/dat_0c952f80.inc"
};
static NJS_VECTOR dat_0c95304c[17] = {
#include "b_chaos6/defense_model/dat_0c95304c.inc"
};
static NJS_MODEL dat_0c953118 = {
#include "b_chaos6/defense_model/dat_0c953118.inc"
};
static NJS_OBJECT dat_0c953140 = {
#include "b_chaos6/defense_model/dat_0c953140.inc"
};
static NJS_MATERIAL dat_0c953174[1] = {
#include "b_chaos6/defense_model/dat_0c953174.inc"
};
static Sint16 dat_0c953188[17] = {
#include "b_chaos6/defense_model/dat_0c953188.inc"
};
static Sint16 dat_0c9531aa[97] = {
#include "b_chaos6/defense_model/dat_0c9531aa.inc"
};
static NJS_COLOR dat_0c95326c[14] = {
#include "b_chaos6/defense_model/dat_0c95326c.inc"
};
static NJS_COLOR dat_0c9532a4[96] = {
#include "b_chaos6/defense_model/dat_0c9532a4.inc"
};
static NJS_MESHSET dat_0c953424[2] = {
#include "b_chaos6/defense_model/dat_0c953424.inc"
};
static NJS_POINT3 dat_0c953454[33] = {
#include "b_chaos6/defense_model/dat_0c953454.inc"
};
static NJS_VECTOR dat_0c9535e0[33] = {
#include "b_chaos6/defense_model/dat_0c9535e0.inc"
};
static NJS_MODEL dat_0c95376c = {
#include "b_chaos6/defense_model/dat_0c95376c.inc"
};
#if REGION <= REGION_JAPAN
NJS_OBJECT chaos6_defense_object = {
#include "b_chaos6/defense_model/chaos6_defense_object.inc"
};
#else
NJS_OBJECT chaos6_defense_object[1] = {
#include "b_chaos6/defense_model/chaos6_defense_object.inc"
};
#endif
