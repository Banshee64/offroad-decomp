/* kmc-flags: -g */
#include "offroad_object.h"
extern ObjDelayedFlyCtx *gCurrentTask; /* current scheduler context */
extern void TaskSetNext(u32 callback, s32 delay);
extern s32 gRaceStarted;
extern s32 RaceAnyPlayerAtSector(s32);
extern void ObjFlyClimbStep(void);

/* Wait until the race has started and a player is within two sectors of the
   object's sector (task section); then restore its ground slot (homeSlot), clear the
   sound handle and start ObjFlyClimbStep. */
void ObjCellFlyWait(void)
{
    if (gRaceStarted != 0 && RaceAnyPlayerAtSector(gCurrentTask->section - 2) != 0) {
        gCurrentTask->obj->slot = gCurrentTask->homeSlot;
        gCurrentTask->sound = 0;
        TaskSetNext((u32)ObjFlyClimbStep, 0);
        return;
    }
    TaskSetNext(gCurrentTask->callback, 1);
}
