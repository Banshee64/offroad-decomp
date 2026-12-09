/* kmc-flags: -g */
#include "offroad_types.h"

extern int gViewIndex;
extern float *gCamera;
extern float gCameraYawCos[], gCameraYawSin[];
extern float gBillboardMtx[3][4];

/* Mix the first/third components of three rows using indexed coefficients. */
void GfxBuildBillboardMtx(void) {
    int index = gViewIndex;
    float *matrix = gCamera;
    float *a = &gCameraYawCos[index];
    float *b = &gCameraYawSin[index];
    gBillboardMtx[0][0] = matrix[3] * *a - matrix[5] * *b;
    gBillboardMtx[0][1] = matrix[4];
    gBillboardMtx[0][2] = matrix[3] * *b + matrix[5] * *a;
    gBillboardMtx[1][0] = matrix[7] * *a - matrix[9] * *b;
    gBillboardMtx[1][1] = matrix[8];
    gBillboardMtx[1][2] = matrix[7] * *b + matrix[9] * *a;
    gBillboardMtx[2][0] = matrix[11] * *a - matrix[13] * *b;
    gBillboardMtx[2][1] = matrix[12];
    gBillboardMtx[2][2] = matrix[11] * *b + matrix[13] * *a;
}
