/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_projection.h"
/* Wheel transform, low detail: ObjXformWheel mode 1 (the wheel's alternate y,
   4 vertices). body and viewMtx go unread (ObjXformWheel declares the wheel
   as floats and those two as ints). */
void ObjXformWheelQuad(float height, BodyWheel *wheel, float matrix[][4], RacerBody *body, float viewMtx[][4]) {
    ObjXformWheel(height, (float *)wheel, matrix, (int)body, (int)viewMtx, 1);
}
