/* the runtime's float constants that the exp and pow ADVERTISE adds read
 * (_in_exps.c, _in_pows.c, _in_logs.c, _i_ldes.c), as floats of the same
 * bits as sdk/runtime/consts.c's. the main executable's consts.c defines
 * them as words, which the checks of the link (tools/decls.py) admit only
 * for the runtime's own objects, so ADVERTISE holds its own */
const float _IFNANS = __builtin_nanf("1"); /* 0x7f800001, quiet on the SH-4 */
const float _IFZEROS = 0.0F;
const float _IFINFS = __builtin_inff();
const float _IFONES = 1.0F;
const float _HALFS = 0.5F;
const float _LOGE2S = 0x1.62e43p-1F; /* 0x3f317218 */
const float _NIFZEROS = -0.0F;
const float _NIFINFS = -__builtin_inff();
const float _NIFONES = -1.0F;
