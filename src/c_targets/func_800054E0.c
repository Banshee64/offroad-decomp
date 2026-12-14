/* kmc-flags: -g */
#include "offroad_camera.h"

extern s32 gCameraView;
extern s32 gCameraMode[];
extern SceneObject *gCameraTargets[];
extern Camera *gCamera;
extern s32 gPlayerRacers[];
extern Racer gRacers[];
extern Racer gCameraFollower[];
extern s32 gCameraEasing[];
extern CameraParams gCameraKeyParams[];
extern CameraParams gCameraTarget[];
extern CameraParams gCameraPreset11; /* gCameraPresets[11] */
extern CameraParams *gCameraPresets[];
extern s32 AngleAtan2Lerp(float, float);
extern void CameraEaseKeyParams(CameraParams *);
extern void CameraAdjustToRoad(CameraParams *);
extern void CameraFollow(CameraParams *);
extern void CameraUpdateFollower(void);

/* Camera modes 10 and 11 for the current player: mode 10 aims at the
   player's object and switches to mode 11 once player 1's racer is more than
   1280 ahead of the camera follower, seeding the gCameraKeyParams target; mode 11 eases towards the
   mode's preset. Then CameraUpdateFollower. */
void CameraModeWaitChase(void)
{
    s32 gap;

    switch (gCameraMode[gCameraView]) {
    case 10:
        gCamera->angle[1] = AngleAtan2Lerp(gCameraTargets[gCameraView]->pos.x - gCamera->eye.x,
                                          gCameraTargets[gCameraView]->pos.z - gCamera->eye.z);
        gap = gRacers[gPlayerRacers[0]].progress - gCameraFollower[gCameraView].progress;
        if (gap <= 1280) {
            break;
        }
        gCameraEasing[gCameraView] = 1;
        gCameraMode[gCameraView] = 11;
        gCameraKeyParams[gCameraView].pitch = gCamera->angle[0];
        gCameraKeyParams[gCameraView].yaw = gCameraTargets[gCameraView]->angle[1] - gCamera->angle[1];
        gCameraKeyParams[gCameraView].roll = 0;
        gCameraKeyParams[gCameraView].height = 0.0f;
        gCameraKeyParams[gCameraView].dist = gap;
        gCameraKeyParams[gCameraView].blend[0] = gCameraPreset11.blend[0];
        gCameraKeyParams[gCameraView].blend[1] = gCameraPreset11.blend[1];
        gCameraKeyParams[gCameraView].blend[2] = gCameraPreset11.blend[2];
        gCameraKeyParams[gCameraView].followRate[0] = gCameraPreset11.followRate[0];
        gCameraKeyParams[gCameraView].followRate[1] = gCameraPreset11.followRate[1];
        gCameraKeyParams[gCameraView].followRate[2] = gCameraPreset11.followRate[2];
    case 11:
        CameraEaseKeyParams(gCameraPresets[gCameraMode[gCameraView]]);
        CameraAdjustToRoad(&gCameraKeyParams[gCameraView]);
        CameraFollow(&gCameraTarget[gCameraView]);
        break;
    }
    CameraUpdateFollower();
}
