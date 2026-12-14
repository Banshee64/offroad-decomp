/* kmc-flags: -g */
#include "offroad_camera.h"

extern s32 gCameraView;
extern CameraKeyTrack gCameraKeysMode7;
extern CameraParams gCameraKeyParams[];
extern CameraParams gCameraTarget[];
extern float gCameraRoadClearance[];
extern void CameraKeyframeStep(CameraKeyTrack *);
extern void CameraFollow(CameraParams *);

/* Camera mode 7: play the gCameraKeysMode7 keyframe track as the target, follow
   it and keep the road clearance 9000 above its height. */
void CameraModeKeyframe(void)
{
    CameraKeyframeStep(&gCameraKeysMode7);
    gCameraTarget[gCameraView] = gCameraKeyParams[gCameraView];
    CameraFollow(&gCameraTarget[gCameraView]);
    gCameraRoadClearance[gCameraView] = gCameraTarget[gCameraView].height + 9000.0f;
}
