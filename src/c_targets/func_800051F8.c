/* kmc-flags: -g */
#include "offroad_camera.h"
#include "offroad_race.h"
extern s32 gCameraEasing[];

extern s32 gStartTime;
extern CameraParams gCameraPreset2;
extern CameraParams gCameraPreset0;
extern s32 gLinkSlot;
extern void CameraEaseKeyParams(CameraParams *);
extern void CameraLoadParams(CameraParams *, s32);
extern void CameraUpdateFollower(void);

/* Camera setup by race progress: in the first half (gRaceTimeLeft below
   half of gStartTime) ease towards the gCameraPreset2 preset (tracking via
   CameraAdjustToRoad in the first quarter, else CameraLoadParams); afterwards
   use the gCameraPreset0 preset, rotated by a fixed angle depending on the
   track's gLinkSlotMask bit, and copy it to the gCameraKeyParams target. */
void CameraModeTimeSplit(void)
{
    if (gRaceTimeLeft < gStartTime / 2) {
        gCameraEasing[gCameraView] = 1;
        CameraEaseKeyParams(&gCameraPreset2);
        if (gRaceTimeLeft < gStartTime / 4) {
            CameraAdjustToRoad(&gCameraKeyParams[gCameraView]);
        } else {
            CameraLoadParams(&gCameraKeyParams[gCameraView], 1);
        }
    } else {
        gCameraTarget[gCameraView] = gCameraPreset0;
        if (gLinkDisabled == 0) {
            if (gLinkSlot & 1) {
                if (gLinkSlotMask & (1 << (gLinkSlot - 1))) {
                    gCameraTarget[gCameraView].yaw += 0xEFA4FA49;
                }
            } else if (gLinkSlotMask & (1 << (gLinkSlot + 1))) {
                gCameraTarget[gCameraView].yaw += 0x105B05B7;
            }
        }
        gCameraKeyParams[gCameraView] = gCameraTarget[gCameraView];
    }
    CameraFollow(&gCameraTarget[gCameraView]);
    CameraUpdateFollower();
}
