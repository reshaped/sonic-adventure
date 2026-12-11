/* the camera action event.c plays once event1_camera's has run */
#ifndef SHOOTING_EVENT1_LAND_CAMERA_H
#define SHOOTING_EVENT1_LAND_CAMERA_H

#include <ninja.h>

#if REGION <= REGION_JAPAN
extern NJS_CACTION event1_land_camera;
#else
extern NJS_CACTION event1_land_camera[];
#endif

#endif
