/* kmc-flags: -g */
#include "offroad_racer.h"
extern u32 *gCurrentTask; /* current scheduler context */
extern u32 gObjFlagHasTask;
extern s32 gNumRacers;
extern Racer *gRacersByPlace[];
extern s32 RaceAnyPlayerBetween(s32, s32);
extern void ObjFree(u32 *);
extern void TaskSetNext(u32 callback, s32 delay);
extern void ObjSlideLoopStep(void);

/* Start ObjSlideLoopStep once a player is in the window before the object's progress
   (task word 15 back, an eighth of it ahead); free the object and end once every
   racer is past its section; otherwise wait a frame. */
void ObjSlideLoopWait(void)
{
    s32 progress = ((s32 *)gCurrentTask[5])[8];
    s32 width = gCurrentTask[15];

    if (RaceAnyPlayerBetween(progress - width, progress + (width >> 3)) != 0) {
        TaskSetNext((u32)ObjSlideLoopStep, 0);
        return;
    }
    if ((s32)gCurrentTask[10] < gRacersByPlace[gNumRacers - 1]->section - 1) {
        u32 *object = (u32 *)gCurrentTask[5];

        object[5] &= ~gObjFlagHasTask;
        ((u32 *)gCurrentTask[5])[22] = 0;
        ObjFree((u32 *)gCurrentTask[5]);
        TaskSetNext(gCurrentTask[1], -1);
        return;
    }
    TaskSetNext(gCurrentTask[1], 1);
}
