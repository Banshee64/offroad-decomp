/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
#include "offroad_projection.h"
/* Wheel transform, full detail: ObjXformWheel mode 0 (24 vertices). Callers pass
   the body and the model-view matrix as the last two arguments; both go unread. */
void ObjXformWheelFull(float height, float *position, float matrix[][4], int body, int viewMtx) {
    ObjXformWheel(height, position, matrix, body, viewMtx, 0);
}
