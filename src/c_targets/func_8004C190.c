#include "offroad_racer.h"
#include "offroad_draw.h"
extern RacerVec3 *gSubXformVertsPtr;

/* Expand the model's six bounds to eight corners, transform them, and select lowest Y. */
RacerVec3 *BoxLowestCorner(SceneModel *model, MtxF34 *matrix)
{
    float *corners = &gXformVertsPtr->x;
    float minimum = gReciprocals[0];
    RacerVec3 *lowest;
    RacerVec3 *out;
    RacerVec3 *point;
    s32 i;
    corners[0] = model->min.x;
    corners[1] = model->min.y;
    corners[2] = model->min.z;
    corners[3] = model->max.x;
    corners[4] = model->min.y;
    corners[5] = model->min.z;
    corners[6] = model->max.x;
    corners[7] = model->min.y;
    corners[8] = model->max.z;
    corners[9] = model->min.x;
    corners[10] = model->min.y;
    corners[11] = model->max.z;
    corners[12] = model->min.x;
    corners[13] = model->max.y;
    corners[14] = model->min.z;
    corners[15] = model->max.x;
    corners[16] = model->max.y;
    corners[17] = model->min.z;
    corners[18] = model->max.x;
    corners[19] = model->max.y;
    corners[20] = model->max.z;
    corners[21] = model->min.x;
    corners[22] = model->max.y;
    corners[23] = model->max.z;
    point = (RacerVec3 *)corners;
    lowest = gSubXformVertsPtr;
    out = lowest;
    for (i = 0; i < 8; i++) {
        out[i].x = (point[i].x * matrix->m[0][0] + point[i].y * matrix->m[0][1]) + point[i].z * matrix->m[0][2];
        out[i].y = (point[i].x * matrix->m[1][0] + point[i].y * matrix->m[1][1]) + point[i].z * matrix->m[1][2];
        out[i].z = (point[i].x * matrix->m[2][0] + point[i].y * matrix->m[2][1]) + point[i].z * matrix->m[2][2];
        if (out[i].y < minimum) {
            minimum = out[i].y;
            lowest = &out[i];
        }
    }
    return lowest;
}
