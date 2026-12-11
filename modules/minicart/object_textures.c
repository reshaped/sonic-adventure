/* the objects' texture names and texlist, then materials and strips of
 * signboard_object's model */
#include <ninja.h>
#include <sg_xpt.h>

#include "minicart/object_textures.h"

#define TEXT_1_LENGTH 6
#define TEXT_2_LENGTH 9
#define TEXT_3_LENGTH 9
#define TEXT_4_LENGTH 9
#define TEXT_5_LENGTH 4
#define TEXT_6_LENGTH 4
#define TEXT_7_LENGTH 4
#define TEXT_8_LENGTH 4
#define TEXT_9_LENGTH 4
#define TEXT_10_LENGTH 4
#define TEXT_11_LENGTH 4
#define TEXT_12_LENGTH 4
#define TEXT_13_LENGTH 6
#define TEXT_14_LENGTH 8
#define TEXT_15_LENGTH 7
#define TEXT_16_LENGTH 11
#define TEXT_17_LENGTH 11
#define TEXT_18_LENGTH 11
#define TEXT_19_LENGTH 9
#define TEXT_20_LENGTH 8
#define TEXT_21_LENGTH 8
#define TEXT_22_LENGTH 8
#define TEXT_23_LENGTH 6
#define TEXT_24_LENGTH 9
#define TEXT_25_LENGTH 11
#define TEXT_26_LENGTH 9
#define TEXT_27_LENGTH 13
#define TEXT_28_LENGTH 13
#define TEXT_29_LENGTH 13
#define TEXT_30_LENGTH 7
#define TEXT_31_LENGTH 9
#define TEXT_32_LENGTH 9
#define TEXT_33_LENGTH 9
#define TEXT_34_LENGTH 9
#define TEXT_35_LENGTH 9
#define TEXT_36_LENGTH 13
#define TEXT_37_LENGTH 13
#define TEXT_38_LENGTH 10
#define TEXT_39_LENGTH 9
#define TEXT_40_LENGTH 9
#define TEXT_41_LENGTH 9
#define TEXT_42_LENGTH 9
#define TEXT_43_LENGTH 9
#if REGION > REGION_JAPAN
#define TEXT_44_LENGTH 15
#define TEXT_45_LENGTH 10
#define TEXT_46_LENGTH 10
#define TEXT_47_LENGTH 10
#define TEXT_48_LENGTH 10
#endif
#include "minicart/object_textures/text.inc"

#if REGION <= REGION_JAPAN
static NJS_TEXNAME obj_mini_cart_textures[43] = {
    {TEXT_1, 0, 0},  {TEXT_2, 0, 0},  {TEXT_3, 0, 0},  {TEXT_4, 0, 0},
    {TEXT_5, 0, 0},  {TEXT_6, 0, 0},  {TEXT_7, 0, 0},  {TEXT_8, 0, 0},
    {TEXT_9, 0, 0},  {TEXT_10, 0, 0}, {TEXT_11, 0, 0}, {TEXT_12, 0, 0},
    {TEXT_13, 0, 0}, {TEXT_14, 0, 0}, {TEXT_15, 0, 0}, {TEXT_16, 0, 0},
    {TEXT_17, 0, 0}, {TEXT_18, 0, 0}, {TEXT_19, 0, 0}, {TEXT_20, 0, 0},
    {TEXT_21, 0, 0}, {TEXT_22, 0, 0}, {TEXT_23, 0, 0}, {TEXT_24, 0, 0},
    {TEXT_25, 0, 0}, {TEXT_26, 0, 0}, {TEXT_27, 0, 0}, {TEXT_28, 0, 0},
    {TEXT_29, 0, 0}, {TEXT_30, 0, 0}, {TEXT_31, 0, 0}, {TEXT_32, 0, 0},
    {TEXT_33, 0, 0}, {TEXT_34, 0, 0}, {TEXT_35, 0, 0}, {TEXT_36, 0, 0},
    {TEXT_37, 0, 0}, {TEXT_38, 0, 0}, {TEXT_39, 0, 0}, {TEXT_40, 0, 0},
    {TEXT_41, 0, 0}, {TEXT_42, 0, 0}, {TEXT_43, 0, 0},
};
#else
/* US 1.005 adds five: the lap signs' textures */
static NJS_TEXNAME obj_mini_cart_textures[48] = {
    {TEXT_1, 0, 0},  {TEXT_2, 0, 0},  {TEXT_3, 0, 0},  {TEXT_4, 0, 0},
    {TEXT_5, 0, 0},  {TEXT_6, 0, 0},  {TEXT_7, 0, 0},  {TEXT_8, 0, 0},
    {TEXT_9, 0, 0},  {TEXT_10, 0, 0}, {TEXT_11, 0, 0}, {TEXT_12, 0, 0},
    {TEXT_13, 0, 0}, {TEXT_14, 0, 0}, {TEXT_15, 0, 0}, {TEXT_16, 0, 0},
    {TEXT_17, 0, 0}, {TEXT_18, 0, 0}, {TEXT_19, 0, 0}, {TEXT_20, 0, 0},
    {TEXT_21, 0, 0}, {TEXT_22, 0, 0}, {TEXT_23, 0, 0}, {TEXT_24, 0, 0},
    {TEXT_25, 0, 0}, {TEXT_26, 0, 0}, {TEXT_27, 0, 0}, {TEXT_28, 0, 0},
    {TEXT_29, 0, 0}, {TEXT_30, 0, 0}, {TEXT_31, 0, 0}, {TEXT_32, 0, 0},
    {TEXT_33, 0, 0}, {TEXT_34, 0, 0}, {TEXT_35, 0, 0}, {TEXT_36, 0, 0},
    {TEXT_37, 0, 0}, {TEXT_38, 0, 0}, {TEXT_39, 0, 0}, {TEXT_40, 0, 0},
    {TEXT_41, 0, 0}, {TEXT_42, 0, 0}, {TEXT_43, 0, 0}, {TEXT_44, 0, 0},
    {TEXT_45, 0, 0}, {TEXT_46, 0, 0}, {TEXT_47, 0, 0}, {TEXT_48, 0, 0},
};
#endif
NJS_TEXLIST obj_mini_cart_texlist = {
#include "minicart/object_textures/obj_mini_cart_texlist.inc"
};
NJS_MATERIAL signboard_materials[8] = {
#include "minicart/object_textures/signboard_materials.inc"
};
Sint16 dat_0ca380e4[32] = {
#include "minicart/object_textures/dat_0ca380e4.inc"
};
Sint16 dat_0ca38124[22] = {
#include "minicart/object_textures/dat_0ca38124.inc"
};
