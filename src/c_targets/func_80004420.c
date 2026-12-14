/* kmc-flags: -g */
#include "offroad_scene.h"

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

/* Per-frame camera task for the view in task word 5: run the view's camera mode
   function, rebuild its inverse view matrix and cache the sine/cosine of its yaw. */
void CameraTask(void)
{
    s32 view = gCurrentTask[5];

    gCameraView = view;
    gCamera = &gCameras[view];
    gCameraModeFuncs[gCameraMode[view]]();
    MtxEulerTransInv(gCamera, &gCamera->eye, gCamera->mtx);
    gCameraYawSin[gCameraView] = AngleSinCos(gCamera->angle[1], &gCameraYawCos[gCameraView]);
    TaskSetNext(gCurrentTask[1], 1);
}
