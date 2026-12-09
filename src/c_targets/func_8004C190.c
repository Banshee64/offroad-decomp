#include "offroad_types.h"
typedef struct { float x, y, z; } Vec3f;
extern float *gXformVertsPtr;
extern Vec3f *gSubXformVertsPtr;
extern float gReciprocals;

/* Expand six bounds to eight corners, transform them, and select lowest Y. */
Vec3f *BoxLowestCorner(float *bounds, float *matrix)
{
    float *corners = gXformVertsPtr;
    float minimum = gReciprocals;
    Vec3f *lowest;
    Vec3f *out;
    Vec3f *point;
    s32 i;
    corners[0] = bounds[1];
    corners[1] = bounds[2];
    corners[2] = bounds[3];
    corners[3] = bounds[4];
    corners[4] = bounds[2];
    corners[5] = bounds[3];
    corners[6] = bounds[4];
    corners[7] = bounds[2];
    corners[8] = bounds[6];
    corners[9] = bounds[1];
    corners[10] = bounds[2];
    corners[11] = bounds[6];
    corners[12] = bounds[1];
    corners[13] = bounds[5];
    corners[14] = bounds[3];
    corners[15] = bounds[4];
    corners[16] = bounds[5];
    corners[17] = bounds[3];
    corners[18] = bounds[4];
    corners[19] = bounds[5];
    corners[20] = bounds[6];
    corners[21] = bounds[1];
    corners[22] = bounds[5];
    corners[23] = bounds[6];
    point = (Vec3f *)corners;
    lowest = gSubXformVertsPtr;
    out = lowest;
    for (i = 0; i < 8; i++) {
        out[i].x = (point[i].x * matrix[0] + point[i].y * matrix[1]) + point[i].z * matrix[2];
        out[i].y = (point[i].x * matrix[4] + point[i].y * matrix[5]) + point[i].z * matrix[6];
        out[i].z = (point[i].x * matrix[8] + point[i].y * matrix[9]) + point[i].z * matrix[10];
        if (out[i].y < minimum) {
            minimum = out[i].y;
            lowest = &out[i];
        }
    }
    return lowest;
}
