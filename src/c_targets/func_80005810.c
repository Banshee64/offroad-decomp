/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_camera.h"
extern CameraKeyTrack gCameraKeysMode6;
extern void CameraUpdateFollower(void);

/* Mode 6: keyframed params (gCameraKeysMode6) adjusted to the road, then
   follow gCameraTarget. */
void CameraModeKeyRoad(void)
{
    CameraKeyframeStep(&gCameraKeysMode6);
    CameraAdjustToRoad(&gCameraKeyParams[gCameraView]);
    CameraFollow(&gCameraTarget[gCameraView]);
    CameraUpdateFollower();
}
