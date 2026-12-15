/* kmc-flags: -g */
#include "offroad_camera.h"

extern CameraParams *gCameraPresets[];
extern void CameraLoadParams(CameraParams *, s32);
extern void CameraUpdateFollower(void);

/* Apply the current player's mode: modes 1 and 2 use CameraAdjustToRoad, anything
   else CameraLoadParams(..., 1); then refresh the player's record. */
void CameraModeFollow(void)
{
    switch (gCameraMode[gCameraView]) {
    case 1:
    case 2:
        CameraAdjustToRoad(gCameraPresets[gCameraMode[gCameraView]]);
        break;
    default:
        CameraLoadParams(gCameraPresets[gCameraMode[gCameraView]], 1);
        break;
    }
    CameraFollow(&gCameraTarget[gCameraView]);
    CameraUpdateFollower();
}
