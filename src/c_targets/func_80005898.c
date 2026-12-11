/* kmc-flags: -g */
#include "offroad_camera.h"

extern s32 gCameraView;
extern CameraKeyTrack gCameraKeysMode7;
extern CameraParams gCameraKeyParams[];
extern CameraParams gCameraTarget[];
extern float gCameraRoadClearance[];
extern void CameraKeyframeStep(CameraKeyTrack *);
extern void CameraFollow(CameraParams *);

void CameraModeKeyframe(void)
{
    CameraKeyframeStep(&gCameraKeysMode7);
    gCameraTarget[gCameraView] = gCameraKeyParams[gCameraView];
    CameraFollow(&gCameraTarget[gCameraView]);
    gCameraRoadClearance[gCameraView] = gCameraTarget[gCameraView].height + 9000.0f;
}
