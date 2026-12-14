/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_projection.h"
/* Wheel transform, low detail: ObjXformWheel mode 1 (the wheel's alternate y,
   4 vertices). body and viewMtx go unread. */
void ObjXformWheelQuad(float height, float *position, float matrix[][4], int body, int viewMtx) {
    ObjXformWheel(height, position, matrix, body, viewMtx, 1);
}
