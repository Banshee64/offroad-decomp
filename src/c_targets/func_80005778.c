/* kmc-flags: -g */
#include "offroad_camera.h"

extern s32 gCameraView;
extern CameraParams gCameraTarget[];
extern s32 AngleAtan2(float, float);
extern void CameraFollow(CameraParams *);
extern void CameraUpdateFollower(void);

void CameraModeAutoPitch(void)
{
    gCameraTarget[gCameraView].pitch = -AngleAtan2(gCameraTarget[gCameraView].height, gCameraTarget[gCameraView].dist);
    CameraFollow(&gCameraTarget[gCameraView]);
    CameraUpdateFollower();
}
