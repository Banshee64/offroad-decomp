/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
#include "offroad_projection.h"
void ObjXformWheelFull(float height, float *position, float matrix[][4], int a, int b) {
    ObjXformWheel(height, position, matrix, a, b, 0);
}
