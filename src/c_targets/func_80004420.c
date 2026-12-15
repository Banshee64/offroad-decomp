/* kmc-flags: -g */
#include "offroad_object.h"
#include "offroad_camera.h"
#include "offroad_draw.h"

extern void (*gCameraModeFuncs[])(void);

/* Per-frame camera task for the view in the task (player): run the view's camera mode
   function, rebuild its inverse view matrix and cache the sine/cosine of its yaw. */
void CameraTask(void)
{
    s32 view = TASK_CTX(PlayerTask)->player;

    gCameraView = view;
    gCamera = &gCameras[view];
    gCameraModeFuncs[gCameraMode[view]]();
    MtxEulerTransInv(gCamera->angle, &gCamera->eye.x, (MtxF34 *)gCamera->mtx); /* Camera.mtx has MtxF34 layout */
    gCameraYawSin[gCameraView] = AngleSinCos(gCamera->angle[1], &gCameraYawCos[gCameraView]);
    TaskSetNext(TASK_CTX(PlayerTask)->callback, 1);
}
