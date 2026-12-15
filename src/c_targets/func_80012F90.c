/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_camera.h"

extern float gBillboardMtx[3][4];

/* Build gBillboardMtx for the current view: the camera matrix rows with their
   x and z columns rotated by the view's cached yaw sine/cosine. */
void GfxBuildBillboardMtx(void) {
    int index = gViewIndex;
    Camera *camera = gCamera;
    float *yawCos = &gCameraYawCos[index];
    float *yawSin = &gCameraYawSin[index];
    gBillboardMtx[0][0] = camera->mtx[0][0] * *yawCos - camera->mtx[0][2] * *yawSin;
    gBillboardMtx[0][1] = camera->mtx[0][1];
    gBillboardMtx[0][2] = camera->mtx[0][0] * *yawSin + camera->mtx[0][2] * *yawCos;
    gBillboardMtx[1][0] = camera->mtx[1][0] * *yawCos - camera->mtx[1][2] * *yawSin;
    gBillboardMtx[1][1] = camera->mtx[1][1];
    gBillboardMtx[1][2] = camera->mtx[1][0] * *yawSin + camera->mtx[1][2] * *yawCos;
    gBillboardMtx[2][0] = camera->mtx[2][0] * *yawCos - camera->mtx[2][2] * *yawSin;
    gBillboardMtx[2][1] = camera->mtx[2][1];
    gBillboardMtx[2][2] = camera->mtx[2][0] * *yawSin + camera->mtx[2][2] * *yawCos;
}
