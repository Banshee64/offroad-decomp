/* kmc-flags: -g */
#include "offroad_camera.h"

extern s32 gCameraView;
extern CameraParams gCameraKeyParams[];

/* Ease the current player's gCameraKeyParams record 5% of the way towards
   `target`, field by field. */
void CameraEaseKeyParams(CameraParams *target)
{
    gCameraKeyParams[gCameraView].pitch += (target->pitch - gCameraKeyParams[gCameraView].pitch) * 0.05f;
    gCameraKeyParams[gCameraView].yaw += (target->yaw - gCameraKeyParams[gCameraView].yaw) * 0.05f;
    gCameraKeyParams[gCameraView].roll += (target->roll - gCameraKeyParams[gCameraView].roll) * 0.05f;
    gCameraKeyParams[gCameraView].height += (target->height - gCameraKeyParams[gCameraView].height) * 0.05f;
    gCameraKeyParams[gCameraView].dist += (target->dist - gCameraKeyParams[gCameraView].dist) * 0.05f;
    gCameraKeyParams[gCameraView].blend[0] += (target->blend[0] - gCameraKeyParams[gCameraView].blend[0]) * 0.05f;
    gCameraKeyParams[gCameraView].blend[1] += (target->blend[1] - gCameraKeyParams[gCameraView].blend[1]) * 0.05f;
    gCameraKeyParams[gCameraView].blend[2] += (target->blend[2] - gCameraKeyParams[gCameraView].blend[2]) * 0.05f;
    gCameraKeyParams[gCameraView].followRate[0] += (target->followRate[0] - gCameraKeyParams[gCameraView].followRate[0]) * 0.05f;
    gCameraKeyParams[gCameraView].followRate[1] += (target->followRate[1] - gCameraKeyParams[gCameraView].followRate[1]) * 0.05f;
    gCameraKeyParams[gCameraView].followRate[2] += (target->followRate[2] - gCameraKeyParams[gCameraView].followRate[2]) * 0.05f;
}
