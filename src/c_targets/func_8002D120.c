/* kmc-flags: -g */
#include "offroad_racer.h"
extern u32 *gCurrentTask; /* current scheduler context */
extern void TaskSetNext(u32 callback, s32 delay);
extern u32 gObjFlagHasTask;
extern s32 gNumRacers;
extern Racer *gRacersByPlace[];
extern void ObjFree(u32 *);

/* Free the object (and end the task) once the last-placed racer is more than one
   section past the object's section (task word 9); until then wait a frame. */
void ObjFreeWhenAllPassed(void)
{
    if ((s32)gCurrentTask[9] < gRacersByPlace[gNumRacers - 1]->section - 1) {
        u32 *object = (u32 *)gCurrentTask[5];

        object[5] &= ~gObjFlagHasTask;
        ((u32 *)gCurrentTask[5])[22] = 0;
        ObjFree((u32 *)gCurrentTask[5]);
        TaskSetNext(gCurrentTask[1], -1);
        return;
    }
    TaskSetNext(gCurrentTask[1], 1);
}
