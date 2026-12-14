/* kmc-flags: -g */
#include "offroad_types.h"

extern int gViewIndex;
extern float *gCamera;
extern float gCameraYawCos[], gCameraYawSin[];
extern float gBillboardMtx[3][4];

/* Build gBillboardMtx for the current view: the camera matrix rows with their
   x and z columns rotated by the view's cached yaw sine/cosine. */
void GfxBuildBillboardMtx(void) {
    int index = gViewIndex;
    float *matrix = gCamera;
    float *yawCos = &gCameraYawCos[index];
    float *yawSin = &gCameraYawSin[index];
    gBillboardMtx[0][0] = matrix[3] * *yawCos - matrix[5] * *yawSin;
    gBillboardMtx[0][1] = matrix[4];
    gBillboardMtx[0][2] = matrix[3] * *yawSin + matrix[5] * *yawCos;
    gBillboardMtx[1][0] = matrix[7] * *yawCos - matrix[9] * *yawSin;
    gBillboardMtx[1][1] = matrix[8];
    gBillboardMtx[1][2] = matrix[7] * *yawSin + matrix[9] * *yawCos;
    gBillboardMtx[2][0] = matrix[11] * *yawCos - matrix[13] * *yawSin;
    gBillboardMtx[2][1] = matrix[12];
    gBillboardMtx[2][2] = matrix[11] * *yawSin + matrix[13] * *yawCos;
}
