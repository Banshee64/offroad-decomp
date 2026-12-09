/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    float x, y, z;
} Vec3f;

typedef struct {
    s32 angle[3];
    float mtx[4][3];
    Vec3f eye;
} Camera; /* 0x48 bytes */

extern u32 *gCurrentTask; /* current scheduler context */
extern s32 gCameraView;
extern s32 gCameraMode[];
extern void (*gCameraModeFuncs[])(void);
extern Camera gCameras[];
extern Camera *gCamera;
extern float gCameraYawSin[];
extern s32 gCameraYawCos[];
extern void MtxEulerTransInv(void *, void *, void *);
extern float AngleSinCos(s32, s32 *);
extern void TaskSetNext(u32 callback, s32 delay);

void CameraTask(void)
{
    s32 i = gCurrentTask[5];

    gCameraView = i;
    gCamera = &gCameras[i];
    gCameraModeFuncs[gCameraMode[i]]();
    MtxEulerTransInv(gCamera, &gCamera->eye, gCamera->mtx);
    gCameraYawSin[gCameraView] = AngleSinCos(gCamera->angle[1], &gCameraYawCos[gCameraView]);
    TaskSetNext(gCurrentTask[1], 1);
}
