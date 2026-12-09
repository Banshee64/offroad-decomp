/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_projection.h"
void ObjXformWheelQuad(float height, float *position, float matrix[][4], int a, int b) {
    ObjXformWheel(height, position, matrix, a, b, 1);
}
