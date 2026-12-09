/* kmc-flags: -g */
#include "offroad_types.h"
extern s32 gCameraView;
extern u8 gCameraKeysMode6[];
extern u8 gCameraKeyParams[];
extern u8 gCameraTarget[];
extern void CameraKeyframeStep(void *);
extern void CameraAdjustToRoad(void *);
extern void CameraFollow(void *);
extern void CameraUpdateFollower(void);

/* Two 44-byte records indexed by gCameraView. */
void CameraModeKeyRoad(void)
{
    CameraKeyframeStep(gCameraKeysMode6);
    CameraAdjustToRoad(gCameraKeyParams + gCameraView * 0x2C);
    CameraFollow(gCameraTarget + gCameraView * 0x2C);
    CameraUpdateFollower();
}
