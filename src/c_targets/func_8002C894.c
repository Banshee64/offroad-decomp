/* kmc-flags: -g */
#include "offroad_object.h"

extern ObjEmitterCtx *gCurrentTask; /* current scheduler context */
extern u8 gLaunchedPieceTemplate[];
extern s32 gFrameTicks;
extern SceneObject *ObjSpawnDropAtCurrent(u8 *model, s32 slot);
extern float RandSignedA(void);
extern float AngleSinCosLerp(s32, float *);
extern void TaskSetNext(u32 callback, s32 delay);

/* Spawn a piece (model gLaunchedPieceTemplate) and give its task a random launch
   velocity (task vel) along the context angle, then move it one
   step. */
void ObjEmitLaunchedPiece(void)
{
    SceneObject *object = ObjSpawnDropAtCurrent(gLaunchedPieceTemplate, gCurrentTask->section);
    SceneTask *task;

    if (object != 0 && (task = object->task) != 0) {
        float f = RandSignedA() /* launch speed, later reused for elapsed time */ * 23.466667f + 31.288889f;
        float yawSin = AngleSinCosLerp(gCurrentTask->angle, &task->vel[0]);

        task->vel[1] = yawSin;
        task->vel[2] = task->vel[0] * -11.733334f - f * yawSin;
        task->vel[0] = task->vel[1] * -11.733334f + f * task->vel[0];
        task->vel[1] = RandSignedA() * 26.400002f + 52.800003f;
        f = (float)gFrameTicks;
        object->pos.x += f * task->vel[0];
        object->pos.y += f * task->vel[1] + object->model->max.y * 0.67f;
        object->pos.z += f * task->vel[2];
    }
    TaskSetNext(gCurrentTask->callback, 1);
}
