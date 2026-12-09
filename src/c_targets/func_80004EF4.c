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
extern s32 gCameraMode[];
extern Record80102288 gCameraTarget[];
extern Record80102288 *gCameraPresets[];
extern void CameraAdjustToRoad(Record80102288 *);
extern void CameraLoadParams(Record80102288 *, s32);
extern void CameraFollow(Record80102288 *);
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
