/* kmc-flags: -g */
#include "offroad_object.h"
extern ObjSlideCtx *gCurrentTask; /* current scheduler context */
extern u32 gObjFlagHasTask;
extern s32 gNumRacers;
extern Racer *gRacersByPlace[];
extern s32 RaceAnyPlayerBetween(s32, s32);
extern void ObjFree(SceneObject *);
extern void TaskSetNext(u32 callback, s32 delay);
extern void ObjSlideLoopStep(void);

/* Start ObjSlideLoopStep once a player is in the window before the object's progress
   (the task's window back, an eighth of it ahead); free the object and end once every
   racer is past its section; otherwise wait a frame. */
void ObjSlideLoopWait(void)
{
    s32 progress = gCurrentTask->obj->progress;
    s32 width = gCurrentTask->window;

    if (RaceAnyPlayerBetween(progress - width, progress + (width >> 3)) != 0) {
        TaskSetNext((u32)ObjSlideLoopStep, 0);
        return;
    }
    if (gCurrentTask->cell < gRacersByPlace[gNumRacers - 1]->section - 1) {
        SceneObject *object = gCurrentTask->obj;

        object->flags &= ~gObjFlagHasTask;
        gCurrentTask->obj->task = 0;
        ObjFree(gCurrentTask->obj);
        TaskSetNext(gCurrentTask->callback, -1);
        return;
    }
    TaskSetNext(gCurrentTask->callback, 1);
}
