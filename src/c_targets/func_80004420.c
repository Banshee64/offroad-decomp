/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *gCurrentTask; /* current scheduler context */
extern s32 gCameraView;
extern s32 gCameraMode[];
extern void (*gCameraModeFuncs[])(void);
extern u8 gCameras[]; /* 0x48-byte records */
extern u8 *gCamera;
extern float gCameraYawSin[];
extern s32 gCameraYawCos[];
extern void MtxEulerTransInv(void *, void *, void *);
extern float AngleSinCos(s32, s32 *);
extern void TaskSetNext(u32 callback, s32 delay);

void CameraTask(void)
{
    s32 i = gCurrentTask[5];

    gCameraView = i;
    gCamera = gCameras + i * 0x48;
    gCameraModeFuncs[gCameraMode[i]]();
    MtxEulerTransInv(gCamera, gCamera + 0x3C, gCamera + 0xC);
    gCameraYawSin[gCameraView] = AngleSinCos(*(s32 *)(gCamera + 4), &gCameraYawCos[gCameraView]);
    TaskSetNext(gCurrentTask[1], 1);
}
