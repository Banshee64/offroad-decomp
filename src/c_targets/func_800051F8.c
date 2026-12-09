/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    s32 value;
    s32 unk4;
    s32 unk8;
    float unkC;
    float unk10;
    float unk14[6];
} Record80102288; /* 44 bytes */

extern s32 gCameraView;
extern u32 gRaceTimeLeft;
extern s32 gStartTime;
extern s32 gCameraEasing[];
extern Record80102288 gCameraPreset2;
extern Record80102288 gCameraPreset0;
extern Record80102288 gCameraKeyParams[];
extern Record80102288 gCameraTarget[];
extern s32 gLinkDisabled;
extern s32 gLinkSlot;
extern u32 gLinkSlotMask;
extern void CameraEaseKeyParams(Record80102288 *);
extern void CameraAdjustToRoad(Record80102288 *, s32);
extern void CameraLoadParams(Record80102288 *, s32);
extern void CameraFollow(Record80102288 *);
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
            CameraAdjustToRoad(&gCameraKeyParams[gCameraView], 1);
        } else {
            CameraLoadParams(&gCameraKeyParams[gCameraView], 1);
        }
    } else {
        gCameraTarget[gCameraView] = gCameraPreset0;
        if (gLinkDisabled == 0) {
            if (gLinkSlot & 1) {
                if (gLinkSlotMask & (1 << (gLinkSlot - 1))) {
                    gCameraTarget[gCameraView].unk4 += 0xEFA4FA49;
                }
            } else if (gLinkSlotMask & (1 << (gLinkSlot + 1))) {
                gCameraTarget[gCameraView].unk4 += 0x105B05B7;
            }
        }
        gCameraKeyParams[gCameraView] = gCameraTarget[gCameraView];
    }
    CameraFollow(&gCameraTarget[gCameraView]);
    CameraUpdateFollower();
}
