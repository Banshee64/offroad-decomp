/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
#include "offroad_projection.h"
/* Wheel transform, full detail: ObjXformWheel mode 0 (24 vertices). Callers pass
   the body and the model-view matrix as the last two arguments; both go unread
   (ObjXformWheel declares the wheel as floats and those two as ints). */
void ObjXformWheelFull(float height, BodyWheel *wheel, float matrix[][4], RacerBody *body, float viewMtx[][4]) {
    ObjXformWheel(height, (float *)wheel, matrix, (int)body, (int)viewMtx, 0);
}
