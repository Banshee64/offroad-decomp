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
extern u8 D_8006C5A8[];
extern Record80102288 gCameraKeyParams[];
extern Record80102288 gCameraTarget[];
extern float gCameraRoadClearance[];
extern void CameraKeyframeStep(void *);
extern void CameraFollow(Record80102288 *);

void CameraModeKeyframe(void)
{
    CameraKeyframeStep(D_8006C5A8);
    gCameraTarget[gCameraView] = gCameraKeyParams[gCameraView];
    CameraFollow(&gCameraTarget[gCameraView]);
    gCameraRoadClearance[gCameraView] = gCameraTarget[gCameraView].unk10 + 9000.0f;
}
