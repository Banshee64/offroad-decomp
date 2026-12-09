/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    s32 value;
    s32 unk4[2];
    float unkC;
    float unk10;
    s32 unk14[6];
} Record80102288; /* 44 bytes */

extern s32 gCameraView;
extern Record80102288 gCameraTarget[];
extern s32 AngleAtan2(float, float);
extern void CameraFollow(Record80102288 *);
extern void CameraUpdateFollower(void);

void CameraModeAutoPitch(void)
{
    gCameraTarget[gCameraView].value = -AngleAtan2(gCameraTarget[gCameraView].unk10, gCameraTarget[gCameraView].unkC);
    CameraFollow(&gCameraTarget[gCameraView]);
    CameraUpdateFollower();
}
