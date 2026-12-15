/* kmc-flags: -g */
#include "offroad_object.h"
extern s32 RaceAnyPlayerBetween(s32, s32);
extern void ObjSlideLoopStep(void);

/* Start ObjSlideLoopStep once a player is in the window before the object's progress
   (the task's window back, an eighth of it ahead); free the object and end once every
   racer is past its section; otherwise wait a frame. */
void ObjSlideLoopWait(void)
{
    s32 progress = TASK_CTX(ObjSlideCtx)->obj->progress;
    s32 width = TASK_CTX(ObjSlideCtx)->window;

    if (RaceAnyPlayerBetween(progress - width, progress + (width >> 3)) != 0) {
        TaskSetNext((u32)ObjSlideLoopStep, 0);
        return;
    }
    if (TASK_CTX(ObjSlideCtx)->cell < gRacersByPlace[gNumRacers - 1]->section - 1) {
        SceneObject *object = TASK_CTX(ObjSlideCtx)->obj;

        object->flags &= ~gObjFlagHasTask;
        TASK_CTX(ObjSlideCtx)->obj->task = 0;
        ObjFree(TASK_CTX(ObjSlideCtx)->obj);
        TaskSetNext(TASK_CTX(ObjSlideCtx)->callback, -1);
        return;
    }
    TaskSetNext(TASK_CTX(ObjSlideCtx)->callback, 1);
}
